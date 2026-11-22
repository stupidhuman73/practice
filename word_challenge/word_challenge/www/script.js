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
const adminBtn = document.getElementById("adminBtn");

// ========== 2. 辅助函数：检查管理员权限 ==========
async function checkAdminPermission(username) {
    if (!username) {
        adminBtn.style.display = "none";
        return;
    }
    try {
        const res = await fetch(`/api/check_admin?name=${encodeURIComponent(username)}`);
        if (res.ok) {
            adminBtn.style.display = "inline-block"; // 是管理员，显示按钮
        } else {
            adminBtn.style.display = "none";         // 不是管理员，隐藏
        }
    } catch (err) {
        console.error("管理员权限检测失败", err);
        adminBtn.style.display = "none";
    }
}

// ========== 3. 页面加载时：恢复登录状态 ==========
window.onload = function() {
    const savedUser = sessionStorage.getItem("currentUser");
    if (savedUser) {
        userName.textContent = "用户名：" + savedUser;
        showLoggedIn(savedUser);
        
        // 查管理员权限
        checkAdminPermission(savedUser); 

        // 顺手拉取一下 ID
        fetch("/getID", {
            method: "POST",
            headers: { "Content-Type": "application/x-www-form-urlencoded; charset=utf-8" },
            body: "name=" + encodeURIComponent(savedUser)
        })
        .then(res => res.text())
        .then(idData => {
            userID.textContent = idData.includes("未找到") ? "ID: 未知" : "ID: " + idData;
        })
        .catch(err => console.error("获取ID失败", err));
    }
};

// ========== 4. 打开 / 关闭 登录面板 ==========
loginBtn.addEventListener("click", () => {
    loginPanel.classList.remove("hidden");
    loginMsg.textContent = "";
});
closePanel.addEventListener("click", () => {
    loginPanel.classList.add("hidden");
});

// ========== 5. 核心逻辑：登录 ==========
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
            
            // 存下登录状态
            sessionStorage.setItem("currentUser", name); 

            // 🔥 查管理员权限
            checkAdminPermission(name);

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

// ========== 6. 核心逻辑：注册 ==========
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

// ========== 7. 退出登录 ==========
logoutBtn.addEventListener("click", () => {
    welcomeMsg.textContent = "";
    logoutBtn.style.display = "none";
    loginBtn.style.display = "inline-block";
    userID.textContent = "";
    userName.textContent = "";
    
    // 清除缓存
    sessionStorage.removeItem("currentUser");

    // 🔥 隐藏管理员按钮
    adminBtn.style.display = "none"; 
});

// ========== 8. 辅助函数：显示已登录状态 ==========
function showLoggedIn(name) {
    welcomeMsg.textContent = "欢迎，" + name;
    loginBtn.style.display = "none";
    logoutBtn.style.display = "inline-block";
}

// ========== 9. 用户信息悬停面板 ==========
welcomeMsg.addEventListener("mouseover", () => {
    userInformation.classList.remove("hidden");
});
welcomeMsg.addEventListener("mouseout", () => {
    userInformation.classList.add("hidden");
});