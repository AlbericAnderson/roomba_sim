#ifndef CREATE_GAZEBO_CLIFF_MODEL_PLUGIN_HPP
#define CREATE_GAZEBO_CLIFF_MODEL_PLUGIN_HPP

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/bool.hpp>
#include <create_msgs/msg/cliff.hpp>

namespace create_gazebo_plugins
{
/**
 * Model plugin that consolidates individual cliff sensor sim topics into a single
 * /cliff topic that would be emitted by the ROS driver
 */
class CreateCliffModelRos : public rclcpp::Node
{
public:
    CreateCliffModelRos();
    ~CreateCliffModelRos() = default;

private:
    /**
     * Cliff sensor callback
     */
    void sensorCallback(const std_msgs::msg::Bool::SharedPtr msg, bool& field);

    /**
     * Timer callback to publish combined cliff message
     */
    void timerCallback();

    // Main cliff message publisher
    rclcpp::Publisher<create_msgs::msg::Cliff>::SharedPtr cliff_pub_;
    // Cliff message
    create_msgs::msg::Cliff cliff_msg_;
    // Publish timer
    rclcpp::TimerBase::SharedPtr pub_timer_;

    // Subscribers for individual sensors
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr left_sub_;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr leftfront_sub_;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr right_sub_;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr rightfront_sub_;

    // Individual sensor states
    bool left_state_{false};
    bool leftfront_state_{false};
    bool right_state_{false};
    bool rightfront_state_{false};
};
}

#endif // CREATE_GAZEBO_CLIFF_MODEL_PLUGIN_HPP