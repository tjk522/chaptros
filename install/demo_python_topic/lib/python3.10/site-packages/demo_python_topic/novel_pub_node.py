import rclpy
from rclpy.node import Node
import requests
from example_interfaces.msg import String
from queue import Queue

#小从指定的URL下载小说文本，并按行将其作为ROS消息，每隔5秒发布一行
class NovelPubNode(Node):
    def __init__(self ,node_name):
        super().__init__(node_name)
        self.get_logger().info(f'{node_name},启动!')
        self.novels_queue_ = Queue()  #创建先进先出队列
        self.novel_publisher_=self.create_publisher(String ,'novel',10)    #创建发布者
        self.create_timer(5,self.timer_callback)    #创建5s周期的定时器

    def timer_callback(self):
        # self.novel_pulisher_.publisher()
        if self.novels_queue_.qsize()>0:     #6队列大于0的话
            line = self.novels_queue_.get()   #7取一个数据
            msg=String()                      #8组装成消息
            msg.data=line
            self.novel_publisher_.publish(msg)   #9发布
            self.get_logger().info(f'发布了:{msg}')  #打印日志

    def download(self,url):
        response=requests.get(url)      #1请求
        response.encoding='utf-8'       #2设置编码为utf-8
        text = response.text            #3获取响应文本
        self.get_logger().info(f'下载{url},{len(text)}')
        for line in text.splitlines():     #4按行分割
            self.novels_queue_.put(line)   #5放到队列
        
        #text.splitlines()  #按行分割
        

def main():
    rclpy.init()
    node=NovelPubNode('novel_pub')
    node.download('http://127.0.0.1:8000/novel1.txt')
    rclpy.spin(node)
    rclpy.shutdown()