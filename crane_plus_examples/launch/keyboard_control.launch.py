# keyboard_control.launch.py
import os
import yaml
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.actions import SetParameter

from crane_plus_description.robot_description_loader import RobotDescriptionLoader

# --- YAML/ファイル読み込み用 ---
def load_yaml(package_name, file_path):
    package_path = get_package_share_directory(package_name)
    absolute_file_path = os.path.join(package_path, file_path)
    try:
        with open(absolute_file_path, 'r') as file:
            return yaml.safe_load(file)
    except EnvironmentError:
        return None

def load_file(package_name, file_path):
    package_path = get_package_share_directory(package_name)
    absolute_file_path = os.path.join(package_path, file_path)
    try:
        with open(absolute_file_path, 'r') as file:
            return file.read()
    except EnvironmentError:
        return None


def generate_launch_description():
    # Launch 引数
    declare_port_name = DeclareLaunchArgument(
        'port_name', default_value='/dev/ttyUSB0', description='Set port name for real robot control.'
    )
    declare_use_camera = DeclareLaunchArgument(
        'use_camera', default_value='false', description='Use camera.'
    )
    declare_use_sim_time = DeclareLaunchArgument(
        'use_sim_time', default_value='false', description='Set true when using the gazebo simulator.'
    )

    # --- URDF の読み込み ---
    description_loader = RobotDescriptionLoader()
    description_loader.port_name = LaunchConfiguration('port_name')
    description_loader.use_camera = LaunchConfiguration('use_camera')
    robot_description_content = description_loader.load()
    robot_description = {'robot_description': robot_description_content}

    # --- MoveIt! 設定の読み込み ---
    moveit_config_package = 'crane_plus_moveit_config'

    # SRDF の読み込み
    srdf_file = load_file(moveit_config_package, 'config/crane_plus.srdf')
    robot_description_semantic = {'robot_description_semantic': srdf_file}

    # Kinematics YAML
    kinematics_yaml = load_yaml(moveit_config_package, 'config/kinematics.yaml')
    
    # 【追加】ジョイントターゲットYAMLファイルの絶対パスを取得
    targets_yaml_path = os.path.join(
        get_package_share_directory(moveit_config_package),
        'config',
        'crane_plus_joint_targets.yaml'
    )
    
    # --- demo.launch.py を Include (URDF + SRDF を渡す) ---
    demo_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([
            get_package_share_directory('crane_plus_examples'),
            '/launch/demo.launch.py']),
        launch_arguments={
            'port_name': LaunchConfiguration('port_name'),
            'use_camera': LaunchConfiguration('use_camera'),
            'loaded_description': robot_description_content,
            'robot_description_semantic': srdf_file  # SRDF も渡す
        }.items()
    )

    # use_sim_time を全体に設定
    set_sim_time = SetParameter(
        name='use_sim_time', value=LaunchConfiguration('use_sim_time')
    )

    # --- command_executor ノード ---
    command_executor_node = Node(
        package='crane_plus_examples',
        executable='command_executor',
        output='screen',
        parameters=[
            robot_description,
            robot_description_semantic,
            kinematics_yaml,
            # 【追加】ターゲットファイルの絶対パスを渡す
            {'joint_targets_file': targets_yaml_path}
        ]
    )

    # --- keyboard_commander ノード ---
    keyboard_commander_node = Node(
        package='crane_plus_examples',
        executable='keyboard_commander',
        output='screen'
    )

    return LaunchDescription([
        declare_port_name,
        declare_use_camera,
        declare_use_sim_time,
        set_sim_time,
        demo_launch,
        command_executor_node,
        keyboard_commander_node
    ])
