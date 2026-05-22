#include <gz/sim/System.hh>
#include <gz/plugin/Register.hh>
#include <gz/transport/Node.hh>
#include <gz/msgs/contacts.pb.h>
#include <rclcpp/rclcpp.hpp>
#include <create_msgs/msg/bumper.hpp>
#include <nav_msgs/msg/odometry.hpp>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
#include <tf2/LinearMath/Vector3.h>
#include <tf2/LinearMath/Quaternion.h>
#include <chrono>
#include <functional>
#include <memory>
#include <string>

namespace create_gazebo_plugins
{
class CreateBumperPlugin : public gz::sim::System,
                           public gz::sim::ISystemConfigure
{
public:
    CreateBumperPlugin() = default;

    void Configure(const gz::sim::Entity &,
                   const std::shared_ptr<const sdf::Element> &sdf,
                   gz::sim::EntityComponentManager &,
                   gz::sim::EventManager &) override
    {
        // Read parameters
        topic_name_ = sdf->Get<std::string>("topicName", "/bumper").first;
        front_contact_threshold_ = sdf->Get<double>("frontContactThreshold", 10.0).first;
        double update_rate = sdf->Get<double>("updateRate", 10.0).first;

        // ROS2 node
        if (!rclcpp::ok()) rclcpp::init(0, nullptr);
        ros_node_ = std::make_shared<rclcpp::Node>("create_bumper_plugin");
        bumper_pub_ = ros_node_->create_publisher<create_msgs::msg::Bumper>(topic_name_, 10);

        // Timer
        auto period_ms = std::chrono::milliseconds(static_cast<int>(1000.0 / update_rate));
        timer_ = ros_node_->create_wall_timer(period_ms, [this]() { PublishBumper(); });

        // Subscribe to contacts
        gz_node_.Subscribe("/world/default/contacts", &CreateBumperPlugin::OnContacts, this);

        // Subscribe to odometry for heading
        odom_sub_ = ros_node_->create_subscription<nav_msgs::msg::Odometry>(
            "/odom", 10, [this](nav_msgs::msg::Odometry::UniquePtr msg) {
                tf2::Quaternion q;
                tf2::fromMsg(msg->pose.pose.orientation, q);
                heading_ = tf2::quatRotate(q, tf2::Vector3(1, 0, 0));
            });

        RCLCPP_INFO(ros_node_->get_logger(), "Bumper plugin loaded: topic=%s", topic_name_.c_str());
    }

private:
    void OnContacts(const gz::msgs::Contacts &msg)
    {
        bumper_msg_.is_left_pressed = false;
        bumper_msg_.is_right_pressed = false;

        for (const auto &contact : msg.contact())
        {
            for (const auto &normal : contact.normal())
            {
                tf2::Vector3 n(normal.x(), normal.y(), normal.z());
                n = -n; // outward
                tf2::Vector3 x(1, 0, 0);
                if (heading_.dot(n) >= 0.0)
                {
                    double angle = x.angle(n) * 180.0 / M_PI;
                    if (angle <= front_contact_threshold_)
                        bumper_msg_.is_left_pressed = bumper_msg_.is_right_pressed = true;
                    else if (n.y() > 0.0)
                        bumper_msg_.is_left_pressed = true;
                    else
                        bumper_msg_.is_right_pressed = true;
                }
            }
        }
    }

    void PublishBumper() { bumper_pub_->publish(bumper_msg_); }

    gz::transport::Node gz_node_;
    std::shared_ptr<rclcpp::Node> ros_node_;
    rclcpp::Publisher<create_msgs::msg::Bumper>::SharedPtr bumper_pub_;
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr odom_sub_;
    create_msgs::msg::Bumper bumper_msg_;
    std::string topic_name_;
    double front_contact_threshold_{10.0};
    tf2::Vector3 heading_{1, 0, 0};
};
}


GZ_ADD_PLUGIN(create_gazebo_plugins::CreateBumperPlugin, gz::sim::System)
GZ_ADD_PLUGIN_ALIAS(create_gazebo_plugins::CreateBumperPlugin, "create_bumper_plugin")