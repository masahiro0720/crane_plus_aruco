#include <memory>
#include <string>
#include <unordered_map>
#include <yaml-cpp/yaml.h>
#include <algorithm> // ★追加: std::find を使用するために必要
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32.hpp"
#include "moveit/move_group_interface/move_group_interface.h"

using MoveGroupInterface = moveit::planning_interface::MoveGroupInterface;

static const rclcpp::Logger LOGGER = rclcpp::get_logger("command_executor");

class CommandExecutor : public rclcpp::Node
{
public:
    CommandExecutor(rclcpp::NodeOptions options) : Node("command_executor", options)
    {
        // キーボード入力コマンド購読
        command_subscriber_ = this->create_subscription<std_msgs::msg::Int32>(
            "/crane_plus/command_key", 10,
            std::bind(&CommandExecutor::command_callback, this, std::placeholders::_1));

        // YAML ファイルから Named Target 読み込み
        // Launchオプションで自動宣言されているパラメータを取得
        std::string yaml_file;
        this->get_parameter("joint_targets_file", yaml_file);
        
        if (!load_joint_targets(yaml_file)) {
            RCLCPP_ERROR(this->get_logger(), "Failed to load joint targets from %s", yaml_file.c_str());
        }

        RCLCPP_INFO(this->get_logger(), "Command Executor Initialized.");
    }

    // MoveIt! 初期化（アーム用）
    bool setup_moveit()
    {
        try {
            move_group_arm_ = std::make_unique<MoveGroupInterface>(shared_from_this(), "arm");
            move_group_arm_->setMaxVelocityScalingFactor(1.0);
            move_group_arm_->setMaxAccelerationScalingFactor(1.0);
        } catch (const std::exception &e) {
            RCLCPP_ERROR(this->get_logger(), "MoveIt! setup failed: %s", e.what());
            return false;
        }

        RCLCPP_INFO(this->get_logger(), "MoveIt! setup successful. Moving to home position.");
        execute_target("home");
        return true;
    }

private:
    std::unique_ptr<MoveGroupInterface> move_group_arm_;
    rclcpp::Subscription<std_msgs::msg::Int32>::SharedPtr command_subscriber_;
    std::unordered_map<std::string, std::unordered_map<std::string, double>> joint_targets_;

    // YAML から joint_targets_ に読み込む
    bool load_joint_targets(const std::string& file_path)
    {
        try {
            // YAML 読み込み用
            YAML::Node yaml = YAML::LoadFile(file_path);
            for (auto it = yaml.begin(); it != yaml.end(); ++it) {
                std::string name = it->first.as<std::string>();
                std::unordered_map<std::string, double> joints;
                for (auto jt = it->second.begin(); jt != it->second.end(); ++jt) {
                    joints[jt->first.as<std::string>()] = jt->second.as<double>();
                }
                joint_targets_[name] = joints;
            }
        } catch (const std::exception &e) {
            RCLCPP_ERROR(this->get_logger(), "Error loading YAML: %s", e.what());
            return false;
        }
        return true;
    }

    // MoveIt! で YAML のターゲットを実行
    void execute_target(const std::string& target_name)
    {
        auto it = joint_targets_.find(target_name);
        if (it == joint_targets_.end()) {
            RCLCPP_WARN(this->get_logger(), "Target not found: %s", target_name.c_str());
            return;
        }

        std::map<std::string, double> joint_positions;
        
        // MoveIt! のアームグループに含まれる関節名を取得
        const std::vector<std::string>& active_joints = move_group_arm_->getJointNames();

        for (const auto &pair : it->second) {
            // ターゲットファイル内の関節名が、MoveIt! のアクティブジョイントに含まれているか確認
            if (std::find(active_joints.begin(), active_joints.end(), pair.first) != active_joints.end()) {
                // アーム関節のみをターゲットリストに追加
                joint_positions[pair.first] = pair.second;
            } else {
                // グリッパー（crane_plus_joint_hand）などの無関係な関節は無視する
                RCLCPP_DEBUG(this->get_logger(), "Ignoring non-arm joint: %s for arm group.", pair.first.c_str());
            }
        }

        RCLCPP_INFO(this->get_logger(), "Executing target: %s", target_name.c_str());
        move_group_arm_->setJointValueTarget(joint_positions);
        move_group_arm_->move();
    }

    // コマンド購読コールバック
    void command_callback(const std_msgs::msg::Int32::SharedPtr msg)
    {
        int command = msg->data;
        RCLCPP_INFO(this->get_logger(), "Received command: %d", command);

        switch (command) {
            case 1: execute_target("home"); break;
            case 2: execute_target("pick"); break;
            case 3: execute_target("place"); break;
            case 4: execute_target("right"); break; // ★追加
            case 5: execute_target("left"); break;  // ★追加
            default:
                RCLCPP_WARN(this->get_logger(), "Unknown command: %d", command);
                break;
        }
    }
};

int main(int argc, char ** argv)
{
    rclcpp::init(argc, argv);
    rclcpp::NodeOptions node_options;
    node_options.automatically_declare_parameters_from_overrides(true);

    auto command_executor_node = std::make_shared<CommandExecutor>(node_options);

    if (!command_executor_node->setup_moveit()) {
        rclcpp::shutdown();
        return 1;
    }

    rclcpp::executors::MultiThreadedExecutor executor;
    executor.add_node(command_executor_node);
    executor.spin();
    rclcpp::shutdown();
    return 0;
}
