Word Challenge - 基于 C++ 的高并发全栈背单词系统

这是一个面向儿童单词启蒙的全栈式 Web 应用。包含用户登录注册、拖拽式音节拼写闯关游戏、管理员后台词库管理，以及基于 Python 的自动化图片获取辅助功能。


##核心特性

高性能后端：基于 C++ cpp-httplib 从零构建 Web 服务器，手写线程池与SQLite 连接池，保障高并发下的稳定性。


安全防护：用户密码采用 Argon2 哈希加盐加密；全面使用 SQL 预编译防止注入；严格的前后端双端权限校验。


游戏化前端：原生 JS 实现拖拽拼写交互，配合 CSS3 特效（撒花、抖动反馈）；接入 Web Speech API 实现纯正英文发音。


自动化素材管理：集成 Python 脚本实现一键搜图，C++ 后端自动处理图片流传输、临时文件转正与垃圾清理。


##技术栈

后端：C++ (C++17 标准)、cpp-httplib、SQLite3、Argon2


前端：HTML5、CSS3、原生 JavaScript (Fetch API)


脚本/爬虫：Python 3 (Requests)


工具：Git、Anaconda、ngrok(可选)


##环境准备与配置说明

本项目主要在 Windows 10/11 + Visual Studio 2026 环境下开发。


1. 配置 Python 环境 (用于获取图片)

本项目依赖 Python 从 Icons8 获取图标。推荐使用 Anaconda 进行环境管理：

打开 Anaconda Prompt。

创建一个新的虚拟环境（可选，推荐）：
conda create -n word_spider python=3.9
conda activate word_spider
安装所需的依赖库：
pip install requests
2. 配置 C++ 环境与第三方库
本项目在 Visual Studio 2026 下开发，需要以下第三方库：

cpp-httplib：单头文件库，直接放入项目源码目录即可。

sqlite3：需要 sqlite3.h、sqlite3.lib 和 sqlite3.dll。

argon2：推荐使用 vcpkg 安装（vcpkg install argon2:x64-windows）。

OpenSSL：cpp-httplib 发起 HTTPS 爬虫请求时依赖（通过 vcpkg install openssl 安装）。

##如何在本地跑通项目
#第一步：获取代码与初始化
克隆仓库到本地

配置 C++ 项目属性：

包含目录（Include Directories）：添加包含 sqlite3.h、argon2.h 及第三方库的路径。

库目录（Library Directories）：添加 sqlite3.lib 等路径。

链接器输入（Linker Input）：添加 sqlite3.lib; argon2.lib; ws2_32.lib;。

#第二步：文件与目录准备
在 C++ 项目的生成目录（如 x64/Debug）下，确保有以下文件夹结构：


├── www/                  # 前端静态文件目录

│   ├── images/           # 单词图片存储目录（程序自动创建）

│   ├── audio/            # 单词音频存储目录（程序自动创建）

│   ├── temp_images/      # 爬虫临时图片目录（程序自动创建）

│   ├── index.html        # 首页

│   ├── game.html         # 游戏页

│   ├── admin.html        # 管理员后台

│   ├── style.css

│   ├── game.js

│   └── admin.js

├── scripts/

│   └── spider.py         # Python 爬虫脚本

└── data/

    └── users.db          # SQLite 数据库（首次运行自动生成）


#第三步：配置 Python 解释器路径

打开 AdminRoutes.h，找到调用爬虫的代码，将绝对路径改为你自己电脑上的 Python 路径：



// 找到这行，替换为你自己的路径 (Anaconda Prompt 输入 where python 可查)

std::string command = "\"C:\\你的\\Python\\路径\\python.exe\" scripts/spider.py " + word;

#第四步：编译与运行

在 Visual Studio 中按 F5 编译运行程序。

控制台会输出：[INFO] 数据库初始化成功！ 和 服务器启动，请访问 http://127.0.0.1:8090。

在浏览器中打开 http://127.0.0.1:8090 即可访问前端页面。

##使用指南

#普通用户

在首页点击“登录/注册”，注册一个新账号。

登录成功后，点击“开始挑战”，拖拽下方的字母方块，拼出正确的单词。

拼写正确可进入下一关，通关后系统会自动将成绩同步到数据库。

#管理员配置

设置超级管理员：初次运行后，使用 DB Browser for SQLite 等工具打开 data/users.db。

在 admins 表中插入一条数据，user_id 填你自己账号在 users 表中的 id。

重新刷新网页，右上角会出现 “⚙️ 管理后台” 紫色按钮。

点击进入后台，即可添加词汇、上传图片/音频，或点击“自动搜图”抓取在线图标，还可以通过下发任务的方式让学生们完成任务。

##性能压测 (Benchmark)

本项目使用 [hey](https://github.com/rakyll/hey) 工具进行了本地高并发压力测试，以验证自研线程池与数据库连接池的稳定性。

**测试环境**：Windows 11, 本地 Loopback, 编译器 MSVC 2022

| 测试场景 | 并发数 | 总请求数 | QPS (每秒处理量) | 成功率 | 99% 响应延迟 |

| :--- | :--- | :--- | :--- | :--- | :--- |

| **静态页面** (`/index.html`) | 50 | 1000 | **1952** | 100% | 0.145s |

| **API接口** (`/api/get_tasks`) | 100 | 1000 | **175** | 100% | 5.65s* |

> *注：API 接口在 100 并发下，系统保持 100% 无报错。部分长尾请求（约 2%）出现 5s 延迟，经排查为 SQLite 连接池（容量=5）在极限并发下触发了排队等待机制。这证明了连接池有效保护了 SQLite 数据库，防止了因超出最大并发连接数而导致的服务器崩溃或 `SQL_BUSY` 报错。
