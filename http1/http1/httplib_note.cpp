#include "httplib.h"
#include <iostream>
#include <fstream>
#include <windows.h>
#include "sqlite3.h"
#include <sstream>
#include <argon2.h>
#include <random>
//====================server对象====================
//首先是要创建一个server对象，凭借这个处理任何网页发过来的响应
httplib::Server svr;
//以后处理任何响应都用这个


//====================Get请求====================
//栗子
svr.Get("/hello", [](const httplib::Request& req, httplib::Response& res) {
    res.set_content("你好！这是一个 GET 请求。", "text/plain");
    });
/*
最简单的请求，用sever对象调用
第一个参数为string，用于判断Get的内容
（若第一个参数为".*"，则代表可以接收任何Get请求）
第二个参数为一个lamda表达式，参数格式为(const httplib::Request& req, httplib::Response& res)，代表着request请求和response回复
剩下要执行的代码就写到lamda表达式里就可以

——————res.set_content()——————
设置回复内容，第一个参数为内容，第二个参数为这个内容的类型是什么，两者均为string
————常见的类型————
text/html： HTML文档
text/plain： 纯文本
text/css： Cascading Style Sheets (CSS)
application/json： JSON数据
application/xml： XML数据
image/jpeg： JPEG图像
image/png： PNG图像
application/pdf： PDF文档
——————————————
"text/plain;charset=utf-8"是另一种形式，在类型后面加分号及charset=(编码方式),防止乱码

————————res.status——————
一个值，回复的时候直接赋值即可，代表状态码，默认值为200
——————常用状态码——————
200	    OK，成功	                正常返回页面/数据
404	    Not Found	                请求的路径不存在
500	    Internal Server Error	    服务器内部出错
401	    Unauthorized	            未登录
403	    Forbidden	                已登录但没权限
—————————————————

————————req.(名称)————————
这是发送来的请求可能传递来的信息，类别如下
//——————类别——————
// req.method                   请求方法："GET" / "POST"
// req.path                     请求路径："/login"
// req.target                   路径 + 查询串："/login?from=home"
// req.body                     原始请求体："name=张三&password=123"
// req.params                   所有表单参数的集合，可遍历
// req.headers                  所有请求头的集合，可遍历
// req.remote_addr              客户端 IP
// req.remote_port              客户端端口
// req.get_param_value("key")   取表单参数，返回 string
// req.get_header_value("key")  取请求头，返回 string
// req.has_param("key")         判断参数是否存在
// req.has_header("key")        判断请求头是否存在
// req.is_ssl()                 是否 HTTPS
*/
if (req.path.find("..") != std::string::npos)
{
    res.status = 403;
    res.set_content("403 Forbidden", "text/plain");
    return;
}
//这是一个在get请求中的防入侵设计，避免自动化处理get请求时有人利用这个访问系统内的其他文件
//**********重要内容*********
//所有请求都是先看写在前面的是否匹配，再看后面的，所以要将兜底的写在后面



//====================POST请求====================
//栗子
svr.Post("/greet", [](const httplib::Request& req, httplib::Response& res) {
    std::string name = req.get_param_value("name");
    if (name.empty()) name = "陌生人";
    res.set_content("你好，" + name + "！这是 POST 响应。", "text/plain;charset=utf-8");
    });
/*
参数列表与上文完全相同，主要区别在于用表单形式提交，内容不会直接显示在输入栏内

————req.get_param_value(名字string)——————
获取传递值的语法，传递的值一般写在js文件里，一个请求可以传递多个不同的信息，名字在js中命名
返回值永远为字符串
*/


//====================端口监听=====================
svr.listen("0.0.0.0", 8080);
//           ↑绑定 IP ↑端口号
//
// 第一个参数（IP）：
//   "0.0.0.0"     → 监听所有网卡，局域网/外网都能访问（推荐）
//   "127.0.0.1"   → 只监听本机，其他设备无法访问
//   "192.168.x.x" → 只监听指定网卡
//
// 第二个参数（端口）：
//   0~1023       → 系统端口，需要管理员权限
//   1024~49151   → 用户端口（8080 在此范围）
//   49152~65535  → 动态端口
// 
//程序阻塞于此，等待响应