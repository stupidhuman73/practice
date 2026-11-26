// 获取当前登录用户
const currentUser = sessionStorage.getItem("currentUser");
if (!currentUser) {
    alert("请先登录！");
    window.location.href = "/index.html";
}

// DOM 元素
const wordForm = document.getElementById("wordForm");
const formTitle = document.getElementById("formTitle");
const submitBtn = document.getElementById("submitBtn");
const cancelBtn = document.getElementById("cancelBtn");
const msgBox = document.getElementById("msgBox");
const tableBody = document.querySelector("#wordTable tbody");
const adminNameSpan = document.getElementById("adminName");

adminNameSpan.textContent = `管理员：${currentUser}`;

// 页面初始化
window.onload = async () => {
    try {
        const checkRes = await fetch(`/api/check_admin?name=${encodeURIComponent(currentUser)}`);
        if (!checkRes.ok) {
            alert("❌ 权限不足：你不是管理员！");
            window.location.href = "/index.html";
            return;
        }
        loadAllWords();
    } catch (err) {
        console.error("网络错误:", err);
        alert("网络错误，无法连接到服务器");
    }
};

// 加载所有单词
async function loadAllWords() {
    try {
        tableBody.innerHTML = '<tr><td colspan="6" class="loading">数据加载中...</td></tr>';
        const res = await fetch(`/api/get_all_words?name=${encodeURIComponent(currentUser)}`);
        if (!res.ok) throw new Error("获取数据失败");
        
        const data = await res.json();
        tableBody.innerHTML = "";
        
        if (data.length === 0) {
            tableBody.innerHTML = '<tr><td colspan="6" class="no-data">词库空空如也，快去左侧添加吧！</td></tr>';
            return;
        }

        data.forEach(item => {
            const tr = document.createElement("tr");
            
            const imgHtml = item.image_url 
                ? `<img src="${item.image_url}" class="img-thumb" onerror="this.src='https://via.placeholder.com/45?text=No'">` 
                : `<span class="text-muted">无</span>`;
                
            const audioHtml = item.audio_url 
                ? `<audio controls style="height:30px; width:150px;" src="${item.audio_url}"></audio>` 
                : `<span class="text-muted">无</span>`;

            const sylText = Array.isArray(item.syllables) ? item.syllables.join(" - ") : item.syllables;

            // 🔥 把数据暂时存在 tr 的 dataset 里，方便点击编辑时获取
            tr.dataset.id = item.word_id;
            tr.dataset.word = item.word;
            tr.dataset.syllables = Array.isArray(item.syllables) ? item.syllables.join(",") : item.syllables;
            tr.dataset.image = item.image_url || "";
            tr.dataset.audio = item.audio_url || "";

            tr.innerHTML = `
                <td>${item.word_id}</td>
                <td class="word-cell">${item.word}</td>
                <td class="syllable-cell">${sylText}</td>
                <td>${imgHtml}</td>
                <td>${audioHtml}</td>
                <td>
                    <button class="btn-edit" onclick="editWord(this)">编辑</button>
                    <button class="btn-delete" onclick="deleteWord(${item.word_id})">删除</button>
                </td>
            `;
            tableBody.appendChild(tr);
        });
    } catch (err) {
        console.error("加载词库失败:", err);
        tableBody.innerHTML = '<tr><td colspan="6" class="no-data" style="color:red;">加载失败，请刷新重试</td></tr>';
    }
}

// 点击编辑按钮：回填表单
function editWord(btn) {
    const tr = btn.closest("tr");
    
    // 填充输入框
    document.getElementById("word").value = tr.dataset.word;
    document.getElementById("syllables").value = tr.dataset.syllables;
    
    // 填充隐藏域
    document.getElementById("word_id").value = tr.dataset.id;
    document.getElementById("old_image_url").value = tr.dataset.image;
    document.getElementById("old_audio_url").value = tr.dataset.audio;

    // 清空文件上传框（不覆盖之前的文件）
    document.getElementById("image_file").value = "";
    document.getElementById("audio_file").value = "";

    // 切换 UI 状态为“修改模式”
    formTitle.textContent = "✏️ 修改单词";
    formTitle.style.color = "#f39c12";
    submitBtn.textContent = "保存修改";
    cancelBtn.classList.remove("hidden");

    // 平滑滚动到顶部表单
    window.scrollTo({ top: 0, behavior: 'smooth' });
}

// 重置表单（取消修改或提交成功后）
function resetForm() {
    wordForm.reset();
    document.getElementById("word_id").value = "";
    document.getElementById("old_image_url").value = "";
    document.getElementById("old_audio_url").value = "";

    // 🔥 隐藏预览图
    document.getElementById("selectedImgPreview").style.display = "none";
    document.getElementById("selectedImgPreview").src = "";

    formTitle.textContent = "➕ 添加新单词";
    formTitle.style.color = "var(--text-main)";
    submitBtn.textContent = "提交保存";
    cancelBtn.classList.add("hidden");
    msgBox.className = "msg-box hidden";
}

// 提交表单（根据是否有 word_id 判断是添加还是修改）
wordForm.addEventListener("submit", async (e) => {
    e.preventDefault();
    
    submitBtn.disabled = true;
    submitBtn.textContent = "处理中...";
    msgBox.className = "msg-box hidden";

    const wordId = document.getElementById("word_id").value;
    const formData = new FormData();
    
    // 基础参数
    formData.append("name", currentUser);
    formData.append("word", document.getElementById("word").value.trim());
    formData.append("syllables", document.getElementById("syllables").value.trim());

    // 文件处理
    const imgFile = document.getElementById("image_file").files[0];
    if (imgFile) formData.append("image_file", imgFile);
    const audioFile = document.getElementById("audio_file").files[0];
    if (audioFile) formData.append("audio_file", audioFile);

    let apiUrl = "/api/add_word";
    
    // 如果是修改模式
    if (wordId) {
        apiUrl = "/api/update_word";
        formData.append("word_id", wordId);
        formData.append("old_image_url", document.getElementById("old_image_url").value);
        formData.append("old_audio_url", document.getElementById("old_audio_url").value);
    }

    try {
        const res = await fetch(apiUrl, {
            method: "POST",
            body: formData
        });

        const text = await res.text();

        if (res.ok) {
            msgBox.className = "msg-box success";
            msgBox.textContent = "✅ " + text;
            resetForm(); // 成功后重置
            loadAllWords(); // 刷新列表
        } else {
            msgBox.className = "msg-box error";
            msgBox.textContent = "❌ " + text;
        }
    } catch (err) {
        console.error(err);
        msgBox.className = "msg-box error";
        msgBox.textContent = "❌ 网络请求失败，请检查服务器";
    } finally {
        submitBtn.disabled = false;
        submitBtn.textContent = wordId ? "保存修改" : "提交保存";
        
        setTimeout(() => {
            msgBox.classList.add("hidden");
        }, 5000);
    }
});

// 点击自动搜图
document.getElementById("searchImgBtn").addEventListener("click", async () => {
    const word = document.getElementById("word").value;
    if (!word) { alert("请先输入单词！"); return; }

    const btn = document.getElementById("searchImgBtn");
    btn.disabled = true;
    btn.textContent = "⏳ 抓取中..."; // 增加视觉反馈

    try {
        // 🔥 修复：接口名改为 fetch_images，请求方式改为 POST
        const res = await fetch(`/api/fetch_images`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/x-www-form-urlencoded; charset=utf-8' },
            body: 'word=' + encodeURIComponent(word)
        });

        if (!res.ok) {
            throw new Error(`HTTP error! status: ${res.status}`);
        }

        const data = await res.json();
        const grid = document.getElementById("imageGrid");
        grid.innerHTML = ""; 

        if (data.length === 0) {
            alert("未抓取到图片，请换个单词试试！");
            return;
        }

        data.forEach(url => {
            const img = document.createElement("img");
            img.src = url;
            img.onclick = () => selectImage(url);
            grid.appendChild(img);
        });

        document.getElementById("imgPickerModal").classList.remove("hidden");
    } catch (err) {
        console.error("抓取失败", err);
        alert("抓取失败，请检查服务器后台或稍后再试！");
    } finally {
        btn.disabled = false;
        btn.textContent = "🔍 自动搜图";
    }
});

// 用户选定了图片
function selectImage(url) {
    document.getElementById("old_image_url").value = url; 
    
    const preview = document.getElementById("selectedImgPreview");
    preview.src = url;
    preview.style.display = "block"; // 显示预览
    preview.style.width = "100px";
    preview.style.border = "2px solid #27ae60"; // 绿框提示已选中
    
    closeModal();
}

function closeModal() {
    document.getElementById("imgPickerModal").classList.add("hidden");
}
// 删除单词
async function deleteWord(wordId) {
    // 弹出确认框，防止误触
    if (!confirm("确定要删除这个单词吗？相关的图片和音频也会被清理！")) {
        return;
    }

    try {
        const res = await fetch("/api/delete_word", {
            method: "POST",
            headers: { "Content-Type": "application/x-www-form-urlencoded; charset=utf-8" },
            body: `name=${encodeURIComponent(currentUser)}&word_id=${wordId}`
        });

        const text = await res.text();

        if (res.ok) {
            alert("✅ " + text);
            loadAllWords(); // 刷新列表
        } else {
            alert("❌ 删除失败: " + text);
        }
    } catch (err) {
        console.error("删除请求失败", err);
        alert("网络请求失败，请检查服务器");
    }
}