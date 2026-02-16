使用 OpenGL 和 C 语言编写的简单 3D 赛车游戏完整代码。它基于 GLFW 库创建窗口、处理输入，并利用 OpenGL 核心剖面渲染一个环形赛道和一辆由基本几何体构成的赛车。游戏包含基本的物理模拟（加速、转向、碰撞）和第三人称摄像机。代码在 Arch Linux + Wayland 环境下编译运行（需安装 glfw-wayland 和 mesa 等包）。
功能特性

    赛道：环形赛道，由多个分段组成，每个分段由内外边界构成，具有高度起伏（模拟简单坡道）。

    赛车：由立方体组合而成（车身 + 四个轮子），带有简单光照（漫反射 + 环境光）。

    物理：速度、加速度、转向；碰撞检测限制在赛道边界内。

    摄像机：跟随赛车后方，始终看向赛车。

    输入：W 加速，S 减速/倒车，A/D 转向，ESC 退出。

编译与运行

在 Arch Linux 上安装依赖：
bash

sudo pacman -S glfw-wayland mesa glu

编译代码：
bash

gcc -o racing_game racing_game.c -lglfw -lGL -lm

运行：
bash

./racing_game

    注意：若使用专有 NVIDIA 驱动，可能需要设置环境变量 __GLX_VENDOR_LIBRARY_NAME=nvidia，或者改用 glfw-x11 版本。
