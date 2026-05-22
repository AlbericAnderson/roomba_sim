#include <rclcpp/rclcpp.hpp>
#include <create_msgs/msg/cliff.hpp>
#include <std_msgs/msg/bool.hpp>
#include <functional>
#include <memory>
#include <string>

namespace create_gazebo_plugins
{
class CreateCliffModelPlugin : public rclcpp::Node
{
public:
    CreateCliffModelPlugin(const std::string &name = "create_cliff_model_plugin")
        : Node(name)
    {
        // Parameters
        double update_rate = this->declare_parameter("updateRate", 10.0);
        std::string topic_name = this->declare_parameter("topicName", "/cliff");

        // Publisher
        cliff_pub_ = this->create_publisher<create_msgs::msg::Cliff>(topic_name, 10);

        // Timer
        auto period_ms = std::chrono::milliseconds(static_cast<int>(1000.0 / update_rate));
        timer_ = this->create_wall_timer(period_ms, [this]() { timerCallback(); });

        // Subscribers to individual cliff sensor topics (std_msgs::Bool)
        left_sub_ = this->create_subscription<std_msgs::msg::Bool>(
            "/sim/left_cliff", 1, [this](std_msgs::msg::Bool::UniquePtr msg) { left_state_ = msg->data; });
        right_sub_ = this->create_subscription<std_msgs::msg::Bool>(
            "/sim/right_cliff", 1, [this](std_msgs::msg::Bool::UniquePtr msg) { right_state_ = msg->data; });
        leftfront_sub_ = this->create_subscription<std_msgs::msg::Bool>(
            "/sim/leftfront_cliff", 1, [this](std_msgs::msg::Bool::UniquePtr msg) { leftfront_state_ = msg->data; });
        rightfront_sub_ = this->create_subscription<std_msgs::msg::Bool>(
            "/sim/rightfront_cliff", 1, [this](std_msgs::msg::Bool::UniquePtr msg) { rightfront_state_ = msg->data; });

        RCLCPP_INFO(this->get_logger(), "Cliff model plugin loaded: topic=%s, rate=%.1f Hz", topic_name.c_str(), update_rate);
    }

private:
    void timerCallback()
    {
        auto msg = create_msgs::msg::Cliff();
        msg.is_cliff_left = left_state_;
        msg.is_cliff_front_left = leftfront_state_;
        msg.is_cliff_right = right_state_;
        msg.is_cliff_front_right = rightfront_state_;
        cliff_pub_->publish(msg);
    }

    rclcpp::Publisher<create_msgs::msg::Cliff>::SharedPtr cliff_pub_;
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr left_sub_, right_sub_, leftfront_sub_, rightfront_sub_;
    bool left_state_{false}, right_state_{false}, leftfront_state_{false}, rightfront_state_{false};
};
}

// For use as a standalone node (if you want to run it as a regular ROS2 node)
#include <rclcpp_components/register_node_macro.hpp>
RCLCPP_COMPONENTS_REGISTER_NODE(create_gazebo_plugins::CreateCliffModelPlugin)