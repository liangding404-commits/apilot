APILOT
------
* PREVIEW

  ![image](https://user-images.githubusercontent.com/43668841/234758895-29ce21fa-521a-444f-8318-e00ce991a03c.png)

  ![image](https://user-images.githubusercontent.com/43668841/234758774-851624ee-5f15-4492-bbaf-9239bf5ddb94.png)

  ![image](https://user-images.githubusercontent.com/43668841/231068110-1bd61f5b-8c1f-406b-bacd-419e47289a08.png)
  
  ![image](https://user-images.githubusercontent.com/43668841/231068378-ebbcaafe-55d1-4e18-a08c-8dd01a337a7f.png)
  
  ![image](https://user-images.githubusercontent.com/43668841/231068460-11c7977a-feaa-4f1c-b4be-263d4132d213.png)

* * 使用说明
  * 从版本23.08.01开始必须更新到APM0.90，且NDA和APM不能同时支持
  * 如需同时使用NDA和APM：
    * 使用APM0.85版本
    * 减速控制：将超速摄像头工作方式设为3并重启（注意：APM090将无法连接）
  * 警告：随意修改设置值可能导致事故风险，事故/故障发生时由使用者承担责任
  * 由于修改了Panda代码，如连接到comma connect将被封禁（即使连接也不会上传）！
  * 线路改装：切断SCC模块（雷达）的CCAN连接 -> 连接到panda的CAN2
  * 支持NDA（Neokii）
  * 安装分支
    * comma3设备：c3-master
    * comma2、EON/OnePlus设备：c2-master
  * 信号停止模式
    * 信号停止减速停止状态下按油门踏板：忽略信号
    * 软刹车保持功能：停止状态下按住刹车踏板0.7秒以上：忽略信号并保持停止
  * 已测试车型：SCC模块（雷达）线路改装连接到CAN BUS2的车辆
    * 现代SANTAFE HYBRID 2022（无需改装也可用，但需关闭AEB）（支持RadarTracks）
    * 起亚STINGER
    * 现代GENESIS（使用White PANDA改装MDPS的车辆）
    * KONA EV
    * SANTAFE TM（支持RadarTracks）
    * PALISADE（支持RadarTracks）
  * 介入控制
    * 纵向控制模式
      * 改装线路情况：巡航设置按钮、(+)(-)按钮
      * 原厂线路（关闭SCC模块功能和AEB）：(+)(-)按钮
      * 自动介入功能
      * 无论是否选择档位，只要系好安全带即可介入
    * SCC模式
      * 巡航设置按钮：遵循车辆原厂巡航设置条件
  * 巡航车距：根据速度自动调整车距
    * 第1档：节能模式
    * 第2档：安全驾驶模式
    * 第3档：普通驾驶
    * 第4档：高速模式（不检测信号灯）
  * NOO辅助（Navigate On Openpilot）
    * 该功能是使用C3的内置导航或C2的外部导航（Mappy）进行转向和转弯控制辅助的功能（测试用）
    * 将NOO Helper设为1即可启用
    * 必须安装APM（APilotMan）
    * 安装Mappy
    * 必须将手机连接到PC并执行以下命令：
      * adb shell pm grant com.ajouatom.apilotman android.permission.READ_LOGS
        * https://kibua20.tistory.com/165
        * https://forbes.tistory.com/1256
    * 确认方法：运行Mappy并设置目的地后，如果APilotMan界面显示消息则表示正常工作
    * 工作方式
      * 接收来自Mappy/Waze/Tmap的转向指示信息
      * 从200米处开始待命
      * 左/右变道：匝道入口、出口、汇流点
        * 右侧变道：打转向灯或转向扭矩作用时离开路边即开始变道（正在测试无转向灯变道）
        * 左侧变道：打转向灯或转向扭矩作用时开始变道
      * 左/右转弯
        * 转弯入口前200米：开始左/右变道（路边、BSD工作时不执行）
        * 转弯入口前50米：开始左/右转弯


** 设置：开关
  * Experimental openpilot Longitudinal Control（纵向控制）
    * 不使用原厂SCC功能，选择使用openpilot的巡航控制功能
    * 线路改装时选择此项
    * 未改装线路时，启用RadarTracks(ON)的情况：仅支持测试车型
      * 支持：SANTAFE HEV、NEXO
      * 不支持：GENESIS(DH)、KONA
  * SCC模块连接到BUS2
    * 线路改装并连接到panda的BUS2时打开
  * 启用RadarTracks
    * 忽略SCC模块提供的雷达信息，使用SCC模块内部的雷达信息

* 设置：其他
  * 车型选择：仅可选择现代/起亚车型
  * 更新：当前选择的分支有新更新时应用并重启
    * （注意）必须在关闭发动机后进行！
  * 超速摄像头工作方式
    * 0：不使用
    * 1：使用NDA，安装Neokii的NDA支持终端时自动连接：需要在同一网络下
    * 超速摄像头限速功能始终生效
  * 巡航提示音 
    * 0：无巡航操作提示音
    * 1：部分提示音
    * 2：无所有巡航操作提示音
  * CustomMapBox输入
    * 访问http://IP地址:8082并输入mapboxtoken后自动开启
    * 关闭时删除已输入的Token值
  * 显示调试界面
    * 在屏幕上显示调试信息
  * 显示时间信息
    * 在屏幕上显示时间
  * 保持介入模式
    * 选择纵向控制时有效，挂入D档并系好安全带后首次自动介入
  * 车道模式速度设置
    * 当能见到车道线时自动跟随车道中央行驶
    * 超过设定速度时自动切换到自动车道模式
  * 车道偏移左右校正
  * 方向盘震动功能
    * 具有方向盘震动功能的车辆在超速摄像头减速时会震动两次

* * 设置：巡航
  * 加速时调整巡航速度
    * 当踩下加速踏板超过设定速度时，自动提高设定速度
  * 自动增速模式(100%)
    * 当前车速度加快时，自动将设定速度提高到道路限速 * 比率
    * 0：不使用
  * 跟随前车速度调整巡航速度(+40km/h)
    * 遇到前车时提前将设定速度降低到前车速度
  * 驾驶模式初始值(3)
    * 1：节能模式：限制加速以实现节能驾驶
    * 2：安全模式：比普通驾驶更缓慢加速、减速，与其他车辆保持更远距离
    * 3：普通驾驶模式：常规驾驶模式
    * 4：高速模式：不使用信号灯停止功能
    * 点击屏幕上的距离调整(GAP)显示可切换
    * 长按车距调整(GAP)开关可切换
  * 驾驶模式：节能加速比率
    * 选择节能模式时相对于普通模式的加速比率
  * 驾驶模式：安全比率
    * 安全地按比例调整加速度、车距、减速率等
  * 巡航按钮操作模式 (Cruise Button Mode)
    * 0：普通速度控制 (Normal Mode)
      * (+)(-)短按增减1，长按增减10 (短按：1，长按：±10)
      * (-)按钮：设置为当前速度
    * 1：用户速度控制1 (User1)
      * (+)按钮：一次性提升至道路限速，之后每次+10km/h
      * (-)按钮：设置为当前速度
    * 2：用户速度控制2 (User2)
      * 包含用户速度控制1的功能
      * (-)按钮：再次按下时进入惯性控制模式(巡航关闭)（检测到前车或交通信号时自动开启巡航）
    * 3：用户速度控制3 (User3)
      * (+)按钮：短按+1，长按+10
      * (-)按钮：设置当前速度，之后每次-10，长按-10
    * 4：用户速度控制4 (User4)
      * (+)按钮：短按+1，长按+10
      * (-)按钮：短按-10，长按-10
  * 油门巡航ON：踩下油门超过60%时开启巡航
  * 油门巡航ON：速度(30)：达到指定速度时开启巡航
  * 油门巡航ON：速度设置方式
    * 0：设置为当前速度
    * 1：设置为之前速度
    * 2：仅在有前车时设置为之前速度
  * 使用刹车释放巡航ON：松开刹车时开启巡航功能
  * 刹车释放巡航ON：行驶中，前车(20)：前车距离：松开刹车且前车距离超过设定值时开启巡航
  * 刹车释放巡航ON：停止状态，前车：停止状态下前车在10米内时开启巡航
  * 刹车释放巡航ON：行驶中，速度：0：不使用，松开刹车且速度超过设定值时以当前速度开启巡航
  * 刹车释放巡航ON：行驶中，信号：60km/h以下松开刹车且检测到信号时以当前速度开启巡航


* * 设置：调校
  * 停车距离(600cm)：调整与前车的停车位置
  * 信号灯停车位置调整(200cm)：调整与信号灯的停车位置
  * 信号灯停车模型速度(OFF)：信号灯停车时是否跟随模型提供的速度
    * 不使用
  * 纵向控制：抖动值(8)：值越大车辆对加速/减速的反应越强，但如果刹车效果不好则需逐步提高
  * 纵向控制：前馈增益(106%)：速度规划器的加速度前馈，请勿调整此值！
  * 纵向控制：P增益(100)：车辆速度控制的P增益，建议在50~100之间调整
  * X_EGO_COST(6)：值越高在信号灯停车位置停车越精确
  * J_EGO_COST(5)：固定值
  * A_CHANGE_COST(150)：如果对插队车辆反应过强则调高此值（50~200）
  * DANGER_ZONE_COST(100)：固定值
  * 车距动态控制(OFF)：当前车远离时快速动态应用COST值
  * 车距动态控制：相对速度(110%)：根据与前车的相对速度动态调整车距
  * 车距动态控制：减速(110%)：根据车辆减速度动态调整车距，急减速时保持更远距离
  * 车距比例(100%)
    * 警告：存在碰撞风险
    * 虽然根据速度自动调整车距，但需要更接近时可调整
  * 信号检测减速率(80%)：检测到信号灯时调整减速度以实现缓慢降速
  * 模型自动速度调节应用速度(0)：不使用
  * 初始加速限速(3km/h)：使用节能驾驶模式的加速率直到设定速度
  * 拥堵时应用转向加速比例(ON)：道路状况不佳时使用节能驾驶模式的加速率
  * 加速度控制(100)：需要提高加速度时使用
  * 弯道速度调节(ON)：遇到弯道时自动降低速度

* * 松开油门时
  * 巡航开启条件 
    * 油门巡航ON设置状态
    * 方向盘在20度以内且速度高于油门巡航ON速度，或油门踏板踩下超过60%
    * 未检测到红色信号灯
    * 速度设置
      * 踩下超过60%时使用之前速度
      * 油门巡航ON：根据速度恢复设置恢复速度
  * 巡航关闭条件
    * 软停车
    * 信号检测减速中
    * 低速行驶
    * 速度低于设定值，且前方有车，且正在转弯
  * 巡航速度变更
    * 在0.6秒内松开踏板
    * 高于巡航速度时

* 刹车巡航ON/OFF/速度调节
  * 巡航开启条件
    * 软停车
    * 直行，前车距离超过设定值，转向灯关闭
    * 直行，速度在70公里以内，检测到红色信号灯，转向灯关闭
    * 无前车，速度超过设定值
    * 停止状态，前车在10米(设定值)以内

* 参考设置值：SANTAFE_TM_HEV（SCC线路改装）
  * 转向
    * 车道模式工作速度：0
    * 自动模型转向控制：1
    * 自动模型转向控制：速度：45
    * 自动模型转向控制：时间限制：240
    * 自动变道速度：30
    * 车道偏移左右校正：0
  * 停止
    * 初始加速速度：0
    * 信号灯停车位置调整：200
    * 停车距离：550
    * 停止保持刹车：30
  * 转向调校
    * 实时转向比例应用：100
    * 转向执行器延迟：30
    * 转向降低增量：7
    * 转向提高增量：4
    * 转向速率成本：10
    * 横向加速度成本：100
    * 横向抖动成本：5
    * 横向运动成本：9
    * 路径成本应用：100
  * 行驶设置
    * 安全比率：80
    * 节能加速比率：80
  * 加速设置
    * 加速设置1：200
    * 加速设置2：140
    * 加速设置3：80
    * 加速设置4：70
    * 加速设置5：60
    * 加速设置6：30
  * 行驶调校
    * 变道成本：200
    * 危险区域成本：100
    * 前馈增益：100
    * 抖动值：8
    * Ki速度增益：500
    * Kp速度增益：100
    * 前车危险系数：85
    * 最小跟车距离：10
    * 最大跟车距离：70
    * 信号灯停车减速模型选择：30
    * 信号灯停车减速率：80
  * 减速控制
    * 超速摄像头工作方式：1
    * 超速摄像头减速开始时间：15
    * 超速摄像头减速完成时间：8
    * 弯道速度：1
    * 弯道速度控制指数：15
    * 弯道速度调节比率：130
  * 按钮设置
    * 巡航间距：初始值：4
    * 巡航间距按钮工作模式：2
    * 巡航按钮工作模式：2
  * 自动巡航
    * 刹车释放巡航ON：使用：1
    * 刹车释放巡航ON：停止：1
    * 刹车释放巡航ON：行驶，前车：10
    * 刹车释放巡航ON：行驶，速度：40
    * 刹车释放巡航ON，行驶，信号：1
    * 油门巡航OFF：模式：1
    * 油门巡航ON：使用：1
    * 油门巡航ON：恢复速度：0
    * 油门巡航ON：速度：35
    * 自动速度更新速度：130
    * 自动速度增加模式：130
    * 巡航最低速度：15
  * 显示
    * 显示胎压：1
    * 显示加速度：0
    * 显示设备信息：0
    * 显示雷达检测信息：2
    * 显示附加信息：0
    * 显示车道信息：0
    * 显示路径终点：0
    * 显示模式：2
    * 显示方向盘模式：2
    * 显示方向盘旋转：1
  * 启动
    * SCC线路改装BUS2连接：1
    * 驾驶模式：初始值：3
    * 使用雷达跟踪：1
    * 使用纵向控制：1
    * 软自动保持功能：2
    * 保持介入模式：1
    * 使用自动介入：1
    * 使用方向盘震动功能：0
  * 车距
    * 减速：105
    * 车距：92
    * 相对速度：102
    * 车距比例：95
    * 使用车距动态控制：1
  

![](https://i.imgur.com/b0ZyIx5.jpg)

Table of Contents
=======================

* [What is openpilot?](#what-is-openpilot)
* [Running in a car](#running-on-a-dedicated-device-in-a-car)
* [Running on PC](#running-on-pc)
* [Community and Contributing](#community-and-contributing)
* [User Data and comma Account](#user-data-and-comma-account)
* [Safety and Testing](#safety-and-testing)
* [Directory Structure](#directory-structure)
* [Licensing](#licensing)

---

What is openpilot?
------

[openpilot](http://github.com/commaai/openpilot) is an open source driver assistance system. Currently, openpilot performs the functions of Adaptive Cruise Control (ACC), Automated Lane Centering (ALC), Forward Collision Warning (FCW), and Lane Departure Warning (LDW) for a growing variety of [supported car makes, models, and model years](docs/CARS.md). In addition, while openpilot is engaged, a camera-based Driver Monitoring (DM) feature alerts distracted and asleep drivers. See more about [the vehicle integration](docs/INTEGRATION.md) and [limitations](docs/LIMITATIONS.md).

<table>
  <tr>
    <td><a href="https://youtu.be/NmBfgOanCyk" title="Video By Greer Viau"><img src="https://i.imgur.com/1w8c6d2.jpg"></a></td>
    <td><a href="https://youtu.be/VHKyqZ7t8Gw" title="Video By Logan LeGrand"><img src="https://i.imgur.com/LnBucik.jpg"></a></td>
    <td><a href="https://youtu.be/VxiR4iyBruo" title="Video By Charlie Kim"><img src="https://i.imgur.com/4Qoy48c.jpg"></a></td>
    <td><a href="https://youtu.be/-IkImTe1NYE" title="Video By Aragon"><img src="https://i.imgur.com/04VNzPf.jpg"></a></td>
  </tr>
  <tr>
    <td><a href="https://youtu.be/iIUICQkdwFQ" title="Video By Logan LeGrand"><img src="https://i.imgur.com/b1LHQTy.jpg"></a></td>
    <td><a href="https://youtu.be/XOsa0FsVIsg" title="Video By PinoyDrives"><img src="https://i.imgur.com/6FG0Bd8.jpg"></a></td>
    <td><a href="https://youtu.be/bCwcJ98R_Xw" title="Video By JS"><img src="https://i.imgur.com/zO18CbW.jpg"></a></td>
    <td><a href="https://youtu.be/BQ0tF3MTyyc" title="Video By Tsai-Fi"><img src="https://i.imgur.com/eZzelq3.jpg"></a></td>
  </tr>
</table>


Running on a dedicated device in a car
------

To use openpilot in a car, you need four things
* A supported device to run this software: a [comma three](https://comma.ai/shop/products/three).
* This software. The setup procedure of the comma three allows the user to enter a URL for custom software.
The URL, openpilot.comma.ai will install the release version of openpilot. To install openpilot master, you can use installer.comma.ai/commaai/master, and replacing commaai with another GitHub username can install a fork.
* One of [the 150+ supported cars](docs/CARS.md). We support Honda, Toyota, Hyundai, Nissan, Kia, Chrysler, Lexus, Acura, Audi, VW, and more. If your car is not supported but has adaptive cruise control and lane-keeping assist, it's likely able to run openpilot.
* A [car harness](https://comma.ai/shop/products/car-harness) to connect to your car.

We have detailed instructions for [how to mount the device in a car](https://comma.ai/setup).

Running on PC
------

All of openpilot's services can run as normal on a PC, even without special hardware or a car. To develop or experiment with openpilot you can run openpilot on recorded or simulated data.

With openpilot's tools, you can plot logs, replay drives, and watch the full-res camera streams. See [the tools README](tools/README.md) for more information.

You can also run openpilot in simulation [with the CARLA simulator](tools/sim/README.md). This allows openpilot to drive around a virtual car on your Ubuntu machine. The whole setup should only take a few minutes but does require a decent GPU.

A PC running openpilot can also control your vehicle if it is connected to a [webcam](https://github.com/commaai/openpilot/tree/master/tools/webcam), a [black panda](https://comma.ai/shop/products/panda), and a [harness](https://comma.ai/shop/products/car-harness).

Community and Contributing
------

openpilot is developed by [comma](https://comma.ai/) and by users like you. We welcome both pull requests and issues on [GitHub](http://github.com/commaai/openpilot). Bug fixes and new car ports are encouraged. Check out [the contributing docs](docs/CONTRIBUTING.md).

Documentation related to openpilot development can be found on [docs.comma.ai](https://docs.comma.ai). Information about running openpilot (e.g. FAQ, fingerprinting, troubleshooting, custom forks, community hardware) should go on the [wiki](https://github.com/commaai/openpilot/wiki).

You can add support for your car by following guides we have written for [Brand](https://blog.comma.ai/how-to-write-a-car-port-for-openpilot/) and [Model](https://blog.comma.ai/openpilot-port-guide-for-toyota-models/) ports. Generally, a car with adaptive cruise control and lane keep assist is a good candidate. [Join our Discord](https://discord.comma.ai) to discuss car ports: most car makes have a dedicated channel.

Want to get paid to work on openpilot? [comma is hiring](https://comma.ai/jobs/).

And [follow us on Twitter](https://twitter.com/comma_ai).

User Data and comma Account
------

By default, openpilot uploads the driving data to our servers. You can also access your data through [comma connect](https://connect.comma.ai/). We use your data to train better models and improve openpilot for everyone.

openpilot is open source software: the user is free to disable data collection if they wish to do so.

openpilot logs the road-facing cameras, CAN, GPS, IMU, magnetometer, thermal sensors, crashes, and operating system logs.
The driver-facing camera is only logged if you explicitly opt-in in settings. The microphone is not recorded.

By using openpilot, you agree to [our Privacy Policy](https://comma.ai/privacy). You understand that use of this software or its related services will generate certain types of user data, which may be logged and stored at the sole discretion of comma. By accepting this agreement, you grant an irrevocable, perpetual, worldwide right to comma for the use of this data.

Safety and Testing
----

* openpilot observes ISO26262 guidelines, see [SAFETY.md](docs/SAFETY.md) for more details.
* openpilot has software-in-the-loop [tests](.github/workflows/selfdrive_tests.yaml) that run on every commit.
* The code enforcing the safety model lives in panda and is written in C, see [code rigor](https://github.com/commaai/panda#code-rigor) for more details.
* panda has software-in-the-loop [safety tests](https://github.com/commaai/panda/tree/master/tests/safety).
* Internally, we have a hardware-in-the-loop Jenkins test suite that builds and unit tests the various processes.
* panda has additional hardware-in-the-loop [tests](https://github.com/commaai/panda/blob/master/Jenkinsfile).
* We run the latest openpilot in a testing closet containing 10 comma devices continuously replaying routes.

Directory Structure
------
    .
    ├── cereal              # The messaging spec and libs used for all logs
    ├── common              # Library like functionality we've developed here
    ├── docs                # Documentation
    ├── opendbc             # Files showing how to interpret data from cars
    ├── panda               # Code used to communicate on CAN
    ├── third_party         # External libraries
    ├── pyextra             # Extra python packages
    └── system              # Generic services
        ├── camerad         # Driver to capture images from the camera sensors
        ├── clocksd         # Broadcasts current time
        ├── hardware        # Hardware abstraction classes
        ├── logcatd         # systemd journal as a service
        └── proclogd        # Logs information from /proc
    └── selfdrive           # Code needed to drive the car
        ├── assets          # Fonts, images, and sounds for UI
        ├── athena          # Allows communication with the app
        ├── boardd          # Daemon to talk to the board
        ├── car             # Car specific code to read states and control actuators
        ├── controls        # Planning and controls
        ├── debug           # Tools to help you debug and do car ports
        ├── locationd       # Precise localization and vehicle parameter estimation
        ├── loggerd         # Logger and uploader of car data
        ├── manager         # Deamon that starts/stops all other daemons as needed
        ├── modeld          # Driving and monitoring model runners
        ├── monitoring      # Daemon to determine driver attention
        ├── navd            # Turn-by-turn navigation
        ├── sensord         # IMU interface code
        ├── test            # Unit tests, system tests, and a car simulator
        └── ui              # The UI

Licensing
------

openpilot is released under the MIT license. Some parts of the software are released under other licenses as specified.

Any user of this software shall indemnify and hold harmless Comma.ai, Inc. and its directors, officers, employees, agents, stockholders, affiliates, subcontractors and customers from and against all allegations, claims, actions, suits, demands, damages, liabilities, obligations, losses, settlements, judgments, costs and expenses (including without limitation attorneys’ fees and costs) which arise out of, relate to or result from any use of this software by user.

**THIS IS ALPHA QUALITY SOFTWARE FOR RESEARCH PURPOSES ONLY. THIS IS NOT A PRODUCT.
YOU ARE RESPONSIBLE FOR COMPLYING WITH LOCAL LAWS AND REGULATIONS.
NO WARRANTY EXPRESSED OR IMPLIED.**

---

<img src="https://d1qb2nb5cznatu.cloudfront.net/startups/i/1061157-bc7e9bf3b246ece7322e6ffe653f6af8-medium_jpg.jpg?buster=1458363130" width="75"></img> <img src="https://cdn-images-1.medium.com/max/1600/1*C87EjxGeMPrkTuVRVWVg4w.png" width="225"></img>

[![openpilot tests](https://github.com/commaai/openpilot/workflows/openpilot%20tests/badge.svg?event=push)](https://github.com/commaai/openpilot/actions)
[![Total alerts](https://img.shields.io/lgtm/alerts/g/commaai/openpilot.svg?logo=lgtm&logoWidth=18)](https://lgtm.com/projects/g/commaai/openpilot/alerts/)
[![Language grade: Python](https://img.shields.io/lgtm/grade/python/g/commaai/openpilot.svg?logo=lgtm&logoWidth=18)](https://lgtm.com/projects/g/commaai/openpilot/context:python)
[![Language grade: C/C++](https://img.shields.io/lgtm/grade/cpp/g/commaai/openpilot.svg?logo=lgtm&logoWidth=18)](https://lgtm.com/projects/g/commaai/openpilot/context:cpp)
[![codecov](https://codecov.io/gh/commaai/openpilot/branch/master/graph/badge.svg)](https://codecov.io/gh/commaai/openpilot)
