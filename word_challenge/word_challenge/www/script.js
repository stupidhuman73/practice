// ========== 1. 找到 HTML 元素 ==========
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
const userInformation = document.getElementById("userInformation");
const userID = document.getElementById("userID");
const userName = document.getElementById("userName");

// ========== 2. 页面加载时：恢复登录状态 ==========
window.onload = function() {
    const savedUser = sessionStorage.getItem("currentUser");
    if (savedUser) {
        userName.textContent = "用户名：" + savedUser;
        showLoggedIn(savedUser);
        // 顺手拉取一下 ID
        fetch("/getID", {
            method: "POST",
            headers: { "Content-Type": "application/x-www-form-urlencoded; charset=utf-8" },
            body: "name=" + encodeURIComponent(savedUser)
        })
        .then(res => res.text())
        .then(idData => {
            userID.textContent = idData.includes("未找到") ? "ID: 未知" : "ID: " + idData;
        });
    }
};

// ========== 3. 打开 / 关闭 登录面板 ==========
loginBtn.addEventListener("click", () => {
    loginPanel.classList.remove("hidden");
    loginMsg.textContent = "";
});
closePanel.addEventListener("click", () => {
    loginPanel.classList.add("hidden");
});

// ========== 4. 核心逻辑：登录 ==========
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
    .then(r => r.text().then(text => ({ ok: r.ok, text: text })))
    .then(data => {
        loginMsg.textContent = data.text; 
        
        if (data.ok) {
            // 登录成功
            loginPanel.classList.add("hidden");
            userName.textContent = "用户名：" + name;
            showLoggedIn(name);
            
            // 🔥🔥🔥 存下登录状态！绝对不会丢！
            sessionStorage.setItem("currentUser", name); 

            // 获取ID
            fetch("/getID", {
                method: "POST",
                headers: { "Content-Type": "application/x-www-form-urlencoded; charset=utf-8" },
                body: "name=" + encodeURIComponent(name)
            })
            .then(res => res.text())
            .then(idData => {
                userID.textContent = idData.includes("未找到") ? "ID: 未知" : "ID: " + idData;
            });
        }
    })
    .catch(error => {
        loginMsg.textContent = "网络连接失败，请检查服务器";
    });
});

// ========== 5. 核心逻辑：注册 ==========
doRegister.addEventListener("click", async () => {
    const name = loginName.value;
    const password = loginPassword.value;
    if (!name || !password) {
        loginMsg.textContent = "请输入用户名和密码";
        return;
    }

    try {
        const res = await fetch("/register", {
            method: "POST",
            headers: { "Content-Type": "application/x-www-form-urlencoded; charset=utf-8" },
            body: "name=" + encodeURIComponent(name) + "&password=" + encodeURIComponent(password)
        });
        const message = await res.text();
        loginMsg.textContent = message;
    } catch(error) {
        loginMsg.textContent = "连接出错，请检查服务器";
    }
});

// ========== 6. 退出登录 ==========
logoutBtn.addEventListener("click", () => {
    welcomeMsg.textContent = "";
    logoutBtn.style.display = "none";
    loginBtn.style.display = "inline-block";
    userID.textContent = "";
    userName.textContent = "";
    // 🔥 清除缓存
    sessionStorage.removeItem("currentUser");
});

// ========== 7. 辅助函数 ==========
function showLoggedIn(name) {
    welcomeMsg.textContent = "欢迎，" + name;
    loginBtn.style.display = "none";
    logoutBtn.style.display = "inline-block";
}

// 悬停显示用户信息
welcomeMsg.addEventListener("mouseover", () => {
    userInformation.classList.remove("hidden");
});
welcomeMsg.addEventListener("mouseout", () => {
    userInformation.classList.add("hidden");
});