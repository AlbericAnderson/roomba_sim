#include <gz/sim/System.hh>
#include <gz/plugin/Register.hh>
#include <gz/transport/Node.hh>
#include <gz/msgs/laserscan.pb.h>
#include <gz/sim/components/Name.hh>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/u_int16.hpp>
#include <cmath>
#include <memory>
#include <string>

static constexpr uint16_t MAX_LIGHT_VALUE = 4096;

namespace create_gazebo
{
class LightSensorPlugin : public gz::sim::System,
                          public gz::sim::ISystemConfigure
{
public:
    LightSensorPlugin() = default;

    void Configure(const gz::sim::Entity &entity,
                   const std::shared_ptr<const sdf::Element> &sdf,
                   gz::sim::EntityComponentManager &ecm,
                   gz::sim::EventManager &) override
    {
        std::string topic_name = sdf->Get<std::string>("topicName", "/light").first;
        std::string scan_topic = sdf->Get<std::string>("scanTopic", "").first;

        if (scan_topic.empty())
        {
            auto nameComp = ecm.Component<gz::sim::components::Name>(entity);
            std::string model_name = nameComp ? nameComp->Data() : "unknown";
            std::string sensor_name = sdf->Get<std::string>("sensorName", "light_sensor").first;
            scan_topic = "/world/default/model/" + model_name + "/link/" + sensor_name + "/scan";
        }

        if (!rclcpp::ok()) rclcpp::init(0, nullptr);
        ros_node_ = std::make_shared<rclcpp::Node>("light_sensor_plugin");
        pub_ = ros_node_->create_publisher<std_msgs::msg::UInt16>(topic_name, 10);

        gz_node_.Subscribe(scan_topic,
            std::function<void(const gz::msgs::LaserScan&)>(
                [this](const gz::msgs::LaserScan &msg) {
                    std_msgs::msg::UInt16 ros_msg;
                    if (msg.ranges_size() == 0 || std::isinf(msg.ranges(0)))
                        ros_msg.data = 0;
                    else
                    {
                        double ratio = msg.ranges(0) / msg.range_max();
                        ros_msg.data = static_cast<uint16_t>(MAX_LIGHT_VALUE * (1.0 - ratio));
                    }
                    pub_->publish(ros_msg);
                }
            )
        );

        RCLCPP_INFO(ros_node_->get_logger(), "Light sensor plugin: publishing to %s", topic_name.c_str());
    }

private:
    gz::transport::Node gz_node_;
    std::shared_ptr<rclcpp::Node> ros_node_;
    rclcpp::Publisher<std_msgs::msg::UInt16>::SharedPtr pub_;
};

}

GZ_ADD_PLUGIN(create_gazebo::LightSensorPlugin, gz::sim::System)
GZ_ADD_PLUGIN_ALIAS(create_gazebo::LightSensorPlugin, "light_sensor_plugin")