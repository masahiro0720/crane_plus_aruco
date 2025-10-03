#include <iostream>
#include <string>
#include <unordered_map> // コマンドマップ用
#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32.hpp"
#include "std_msgs/msg/string.hpp" // ★追加: ArUcoからのStringコマンド用

// キーボード制御関連の構造体とスレッドは不要なため、削除しました。
// （TermiosSettings 構造体、std::thread input_thread_、read_keyboard_input() メソッド）

using namespace std::chrono_literals;

class CommandBridge : public rclcpp::Node
{
public:
    CommandBridge() : Node("command_bridge_node") // ノード名をより機能的に変更
    {
        // ロボット制御用トピックへのパブリッシャ
        command_publisher_ = this->create_publisher<std_msgs::msg::Int32>("/crane_plus/command_key", 10);
        
        // ArUcoコントローラーからのStringコマンドを購読するサブスクライバ
        aruco_subscriber_ = this->create_subscription<std_msgs::msg::String>(
            "crane_command", // aruco_controller_node.py で定義されているトピック
            10,
            std::bind(&CommandBridge::aruco_command_callback, this, std::placeholders::_1));

        // 既存のMoveIt!制御に合わせるコマンドマップ (1:home, 2:pick, 3:place, 4:right, 5:left)
        command_map_ = {
            // ArUco ID (String)   -> Int32 Command Value (MoveIt! target index)
            {"RESET_ARM", 1},     // ID 1 (RESET_ARM) -> Command 1 (home)
            {"HOME_POSE", 2},     // ID 2 (HOME_POSE) -> Command 2 (pick)
            {"OPEN_GRIPPER", 3},  // ID 3 (OPEN_GRIPPER) -> Command 3 (place)
            {"CLOSE_GRIPPER", 4}, // ID 4 (CLOSE_GRIPPER) -> Command 4 (right) (注: ロジックに注意)
            {"WAVE_HAND", 5},     // ID 5 (WAVE_HAND) -> Command 5 (left)
        };

        // 【修正箇所】: this->get_logger().info を RCLCPP_INFO に変更
        RCLCPP_INFO(this->get_logger(), "--- Command Bridge Node Started ---");
        RCLCPP_INFO(this->get_logger(), "Subscribing to 'crane_command' and publishing to '/crane_plus/command_key'.");
    }

private:
    rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr command_publisher_;
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr aruco_subscriber_;
    std::unordered_map<std::string, int> command_map_;

    // ArUcoコントローラーからのコマンドを受信したときのコールバック
    void aruco_command_callback(const std_msgs::msg::String::SharedPtr msg)
    {
        std::string received_command = msg->data;
        
        auto it = command_map_.find(received_command);
        
        if (it != command_map_.end()) {
            // Stringコマンドを対応する整数値に変換
            int command_value = it->second;

            auto int_msg = std::make_unique<std_msgs::msg::Int32>();
            int_msg->data = command_value;
            
            command_publisher_->publish(std::move(int_msg));
            // 【修正箇所】: this->get_logger().info を RCLCPP_INFO に変更
            RCLCPP_INFO(this->get_logger(), "Bridge: Received '%s'. Publishing command: %d", 
                        received_command.c_str(), command_value);
        } else {
            // 【修正箇所】: this->get_logger().warn を RCLCPP_WARN に変更
            RCLCPP_WARN(this->get_logger(), "Bridge: Received unknown command string: %s", received_command.c_str());
        }
    }
};

int main(int argc, char ** argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<CommandBridge>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
