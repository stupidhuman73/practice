// ========== 第 1 步：找到 HTML 元素 ==========
const form = document.getElementById("greetForm");
const input = document.getElementById("nameInput");
const result = document.getElementById("result");

// ========== 第 2 步：监听表单提交事件 ==========
form.addEventListener("submit", function(event) {
    event.preventDefault();   // 阻止浏览器默认的刷新行为

    // ========== 第 3 步：获取用户输入 ==========
    const name = input.value;

    // ========== 第 4 步：发送请求给 C++ 服务器 ==========
    fetch("/greet", {
        method: "POST",
        headers: { "Content-Type": "application/x-www-form-urlencoded; charset=utf-8" },
        body: "name=" + encodeURIComponent(name)
    })
    .then(response => response.text())   // 把服务器返回的数据转成字符串
    .then(data => {
        // ========== 第 5 步：把结果显示到页面上 ==========
        result.textContent = data;
    })
    .catch(error => {
        console.error("请求失败:", error);
        result.textContent = "请求失败，请检查服务器。";
    });
});

// ========== 登录相关 ==========
const loginBtn    = document.getElementById("loginBtn");
const logoutBtn   = document.getElementById("logoutBtn");
const loginPanel  = document.getElementById("loginPanel");
const closePanel  = document.getElementById("closePanel");
const doLogin     = document.getElementById("doLogin");
const doRegister  = document.getElementById("doRegister");
const loginName   = document.getElementById("loginName");
const loginPassword = document.getElementById("loginPassword");
const loginMsg    = document.getElementById("loginMsg");
const welcomeMsg  = document.getElementById("welcomeMsg");
const userInformation = document.getElementById("userInformation")
const userID = document.getElementById("userID")
const userName = document.getElementById("userName")

// 打开登录面板
loginBtn.addEventListener("click", () => {
    //当点击登录按钮时显示登录小窗
    loginPanel.classList.remove("hidden");
    loginMsg.textContent = "";
});

// 关闭登录面板
closePanel.addEventListener("click", () => {
    //点击取消时隐藏登录小窗
    loginPanel.classList.add("hidden");
});

// 登录
doLogin.addEventListener("click", () => {
    const name = loginName.value;
    const password = loginPassword.value;
    if (!name || !password) {
        loginMsg.textContent = "请输入用户名和密码";
        return;
    }
    fetch("/login", {
        method: "POST",
        headers: { "Content-Type": "application/x-www-form-urlencoded; charset=utf-8" },
        body: "name=" + encodeURIComponent(name) + "&password=" + encodeURIComponent(password)
    })
    .then(r => r.text())
    .then(data => {
        loginMsg.textContent = data;
        if (data.includes("成功")) {
            loginPanel.classList.add("hidden");
            userName.textContent = "用户名：" + name;
            showLoggedIn(name);
            fetch("/getID",{
                method:"POST",
                headers: { "Content-Type": "application/x-www-form-urlencoded; charset=utf-8" },
                body: "name=" + encodeURIComponent(name)
            })
            .then(res => res.text())
            .then(data =>{
                if (data.includes("未找到")) {
                   userID.textContent = "ID: 未知";
                } else {
                    userID.textContent = "ID: " + data;}
                });
        }
    });
});

// 注册
doRegister.addEventListener("click", () => {
    //获取用户名和密码
    const name = loginName.value;
    const password = loginPassword.value;
    //检测是否为空
    if (!name || !password) {
        loginMsg.textContent = "请输入用户名和密码";
        return;
    }
    //发送请求
    fetch("/register", {
        //请求方法是POST
        method: "POST",
        //请求体的格式是“URL 编码的表单数据
        headers: { "Content-Type": "application/x-www-form-urlencoded; charset=utf-8" },
        //请求体内容由名称与密码两部分组成
        body: "name=" + encodeURIComponent(name) + "&password=" + encodeURIComponent(password)
    })
    //then回调，等服务器回复后再执行 
    .then(r => r.text())// 把服务器返回的数据转成字符串
    .then(data => {
        //将结果返回到屏幕上
        loginMsg.textContent = data;
    });
});

// 退出
logoutBtn.addEventListener("click", () => {
    //清除欢迎信息
    welcomeMsg.textContent = "";
    //隐藏登出按钮
    logoutBtn.style.display = "none";
    //显示登入按钮
    loginBtn.style.display = "inline-block";
});

// 显示已登录状态
function showLoggedIn(name) {
    //显示欢迎信息
    welcomeMsg.textContent = "欢迎，" + name;
    //隐藏登入按钮
    loginBtn.style.display = "none";
    //显示登出按钮
    logoutBtn.style.display = "inline-block";
}

//用户信息面板
welcomeMsg.addEventListener("mouseover", () =>{
    userInformation.classList.remove("hidden");
});

welcomeMsg.addEventListener("mouseout", () =>{
    userInformation.classList.add("hidden");
});