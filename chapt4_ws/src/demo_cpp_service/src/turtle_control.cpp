#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include <chrono>
#include "turtlesim/msg/pose.hpp"
#include "chapt4_interfaces/srv/patrol.hpp"
#include "rcl_interfaces/msg/set_parameters_result.hpp"
using Patrol = chapt4_interfaces::srv::Patrol;
using SetParametersResult = rcl_interfaces::msg::SetParametersResult;
using namespace std::chrono_literals;

class TurtleControlNode: public rclcpp::Node
{
    private:
        OnSetParametersCallbackHandle::SharedPtr parameter_callback_handle_;
        // rclcpp::TimerBase::SharedPtr timer_;    //定时器智能指针
        rclcpp::Service<Patrol>::SharedPtr patrol_service_;
        rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr publisher_;     //发布者智能指针
        rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr subscriber_;      //订阅者智能共享指针
        double target_x_{1.0};   //目标位置x
        double target_y_{1.0};   //目标位置y
        double k_{1.0};   //比例系数， 控制输出=误差 X 比例系数
        double max_speed_{3.0};  //最大线速度


    public:
    explicit TurtleControlNode(const std::string& node_name):Node(node_name)
    {   
        //声明参数，获取参数
        this->declare_parameter("k",1.0);
        this->declare_parameter("max_speed",1.0);
        this->get_parameter("k",k_);
        this->get_parameter("max_speed",max_speed_);
        // this->set_parameter(rclcpp::Parameter("k",2.0));

        parameter_callback_handle_ = this->add_on_set_parameters_callback(
            [&](const std::vector<rclcpp::Parameter> &parameters)->
            rcl_interfaces::msg::SetParametersResult{
                rcl_interfaces::msg::SetParametersResult result;
                result.successful = true;
                for (const auto & parameter : parameters){
                    RCLCPP_INFO(this->get_logger(),"更新参数的值%s=%f",parameter.get_name().c_str(),parameter.as_double());
                    if(parameter.get_name()=="k")
                    {
                        k_=parameter.as_double();
                    }
                     if(parameter.get_name()=="max_speed")
                    {
                        max_speed_=parameter.as_double();
                    }
                }
                return result;
            }
        );

        patrol_service_ = this->create_service<Patrol>("patrol",[&](const Patrol::Request::SharedPtr request,Patrol::Response::SharedPtr response)->void{
            if((0<request->target_x&&request->target_x<12.0f)&&
              (0<request->target_y&&request->target_y<12.0f))
              {
            this->target_x_ = request -> target_x;
            this->target_y_ = request -> target_y;
            response -> result = Patrol::Response::SUCCESS;
              }else{
            response -> result = Patrol::Response::FAIL;
              }
        });
        publisher_=this->create_publisher<geometry_msgs::msg::Twist>("/turtle1/cmd_vel",10);
        subscriber_=this->create_subscription<turtlesim::msg::Pose>("/turtle1/pose",10,
            std::bind(&TurtleControlNode::on_pose_received_,this,std::placeholders::_1));     //因为回调函数有参数，这里要多一个占位符
        // timer_=this->create_wall_timer(1000ms,std::bind(&TurtleControlNode::timer_callback,this));
    
    }


      void on_pose_received_(const turtlesim::msg::Pose::SharedPtr pose)  //参数：收到数据的共享指针
    {   
        //1.获取当前位置
        auto current_x = pose->x;
        auto current_y = pose->y;  
        RCLCPP_INFO(get_logger(),"当前:x=%f,y=%f",current_x,current_y);

        //2.计算当前海龟位置和目标位置之间的距离差和角度差
        auto distance = std::sqrt(
            (target_x_-current_x)*(target_x_-current_x)+
            (target_y_-current_y)*(target_y_-current_y)
        );
        auto angle = std::atan2(target_y_-current_y,target_x_-current_x) - pose->theta;


        //3.控制策略  距离大于0.1继续运动，角度差大于0,2则原地旋转，否则直行
        auto msg = geometry_msgs::msg::Twist();
        if(distance>0.1){
            if(fabs(angle)>0.2){
                msg.angular.z=fabs(angle);
            }else{
                msg.linear.x= k_ * distance; 
            }
        }
        
        if(msg.linear.x>max_speed_){
            msg.linear.x = max_speed_;
        }
        publisher_->publish(msg);
    }


    // void timer_callback()
    // {
    //     auto msg=geometry_msgs::msg::Twist();
    //     msg.linear.x=1.0;
    //     msg.angular.z=0.5;
    //     publisher_->publish(msg);
    // }


};


int main(int argc, char* argv[])
{
    rclcpp::init(argc,argv);
    auto node = std::make_shared<TurtleControlNode>("turtle_control");
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}