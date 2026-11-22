#pragma once
#include <string>
#include <fstream>
#include <sstream>
#include "httplib.h" 

//普通表单和FormData都可以通过这个获取
inline std::string get_request_param(const httplib::Request& req, const std::string& key) {
    if (req.is_multipart_form_data()) {
        return req.form.get_field(key); // 从文件表单中提取文本
    }
    return req.get_param_value(key);    // 从普通表单/URL中提取文本
}

// 声明read_file
std::string read_file(const std::string& path);