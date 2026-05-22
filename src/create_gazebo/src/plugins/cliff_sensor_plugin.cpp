#include <gz/sim/System.hh>
#include <gz/plugin/Register.hh>
#include <gz/transport/Node.hh>
#include <gz/msgs/laserscan.pb.h>
#include <gz/sim/components/Name.hh>        // for Name component
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/bool.hpp>
#include <functional>
#include <memory>
#include <string>

namespace create_gazebo
{
class CliffSensorPlugin : public gz::sim::System,
                          public gz::sim::ISystemConfigure
{
public:
    CliffSensorPlugin() = default;

    void Configure(const gz::sim::Entity &entity,
                   const std::shared_ptr<const sdf::Element> &sdf,
                   gz::sim::EntityComponentManager &ecm,
                   gz::sim::EventManager &) override
    {
        // Read parameters
        double min_range = sdf->Get<double>("cliffRange", 0.05).first;
        std::string topic_name = sdf->Get<std::string>("topicName", "/cliff").first;
        std::string scan_topic = sdf->Get<std::string>("scanTopic", "").first;

        if (scan_topic.empty())
        {
            // Build default topic: /world/default/model/<model_name>/link/<sensor_name>/scan
            auto nameComp = ecm.Component<gz::sim::components::Name>(entity);
            std::string model_name = nameComp ? nameComp->Data() : "unknown";
            std::string sensor_name = sdf->Get<std::string>("sensorName", "cliff_sensor").first;
            scan_topic = "/world/default/model/" + model_name + "/link/" + sensor_name + "/scan";
        }

        // ROS2 node
        if (!rclcpp::ok()) rclcpp::init(0, nullptr);
        ros_node_ = std::make_shared<rclcpp::Node>("cliff_sensor_plugin");
        pub_ = ros_node_->create_publisher<std_msgs::msg::Bool>(topic_name, 10);

        // Subscribe to Gazebo LaserScan – wrap lambda in std::function
        gz_node_.Subscribe(scan_topic,
            std::function<void(const gz::msgs::LaserScan&)>(
                [this, min_range](const gz::msgs::LaserScan &msg) {
                    std_msgs::msg::Bool ros_msg;
                    ros_msg.data = (msg.ranges_size() > 0) ? (msg.ranges(0) > min_range) : false;
                    pub_->publish(ros_msg);
                }
            )
        );

        RCLCPP_INFO(ros_node_->get_logger(), "Cliff sensor plugin: publishing to %s, listening to %s",
                    topic_name.c_str(), scan_topic.c_str());
    }

private:
    gz::transport::Node gz_node_;
    std::shared_ptr<rclcpp::Node> ros_node_;
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr pub_;
};

}

GZ_ADD_PLUGIN(create_gazebo::CliffSensorPlugin, gz::sim::System)
GZ_ADD_PLUGIN_ALIAS(create_gazebo::CliffSensorPlugin, "cliff_sensor_plugin")