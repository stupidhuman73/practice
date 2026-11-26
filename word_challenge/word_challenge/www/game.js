
// ========== 0. 安全拦截 ==========
const currentUser = sessionStorage.getItem("currentUser");
if (!currentUser) {
    // 没登录，直接踹回首页
    window.location.href = "/index.html";
}

// ... 之前的假数据和初始化代码 ...
//==========================================
// 假数据（方便你现阶段测试前端）
// ==========================================
const mockData = [
    {
        word_id: 1,
        word: "cat",
        syllables: ["c", "a", "t"],
        image_url: "https://cdn-icons-png.flaticon.com/512/616/616430.png",
        audio_url: "" // 如果有音频可以填地址
    },
    {
        word_id: 2,
        word: "apple",
        syllables: ["ap", "ple"],
        image_url: "https://cdn-icons-png.flaticon.com/512/415/415733.png",
        audio_url: ""
    }
];

let tasks = [];       // 当前所有题目
let currentIndex = 0; // 当前第几题
let currentWord = null;
let userAnswers = []; // 用户当前填入的答案

// 获取 HTML 元素
const currentNumEl = document.getElementById("current-num");
const totalNumEl = document.getElementById("total-num");
const hintImgEl = document.getElementById("hint-img");
const audioPlayer = document.getElementById("audio-player");
const playAudioBtn = document.getElementById("play-audio-btn");
const dropZonesContainer = document.getElementById("drop-zones");
const dragPool = document.getElementById("draggable-pool");
const nextBtn = document.getElementById("next-btn");

// ==========================================
// 1. 初始化游戏获取数据
// ==========================================
function initGame() {
    const currentUser = sessionStorage.getItem("currentUser");
    
    fetch("/api/get_tasks?name=" + encodeURIComponent(currentUser))
    .then(res => {
        // 🔥 如果服务器报错（如 404/500），直接抛出异常，防止强行解析 JSON 崩溃
        if (!res.ok) throw new Error("网络请求失败，状态码: " + res.status);
        return res.json();
    })
    .then(data => {
        if(data.length === 0) {
            showFeedbackText("太棒了，全都做完啦！🏆", "#f1c40f");
            setTimeout(() => window.location.href = "/index.html", 2000);
            return;
        }
        tasks = data;
        totalNumEl.textContent = tasks.length;
        loadQuestion();
    })
    .catch(err => {
        console.error("获取题目失败", err);
        // 🔥 失败时直接在屏幕中间提示，别让页面卡住
        showFeedbackText("获取题目失败，请刷新重试", "#e74c3c");
    });
}

// ==========================================
// 2. 加载题目并渲染界面
// ==========================================
function loadQuestion() {
   if (currentIndex >= tasks.length) {
        // 🔥 使用特效替代 alert
        showFeedbackText("通关啦！🏆", "#f1c40f");
        
        // 满屏撒花
        const colors = ['#ff9a9e', '#fecfef', '#a1c4fd', '#a8e6cf', '#ffd3b6'];
        for (let i = 0; i < 100; i++) {
            const confetti = document.createElement("div");
            confetti.classList.add("confetti");
            confetti.style.backgroundColor = colors[Math.floor(Math.random() * colors.length)];
            confetti.style.left = Math.random() * 100 + "vw";
            confetti.style.top = "-10px";
            confetti.style.animationDuration = (Math.random() * 1.5 + 1.5) + "s";
            document.body.appendChild(confetti);
            setTimeout(() => confetti.remove(), 3500);
        }

        // 延迟 2.5 秒后自动返回首页
        setTimeout(() => {
            window.location.href = "/index.html";
        }, 2500);
        return;
    }

    currentWord = tasks[currentIndex];
    currentNumEl.textContent = currentIndex + 1;
    nextBtn.style.display = "none"; // 隐藏下一关按钮
    dropZonesContainer.innerHTML = "";
    dragPool.innerHTML = "";
    userAnswers = new Array(currentWord.syllables.length).fill(null);

    // 设置图片
    hintImgEl.src = currentWord.image_url;
    // 设置音频
    if (currentWord.audio_url) audioPlayer.src = currentWord.audio_url;

    // 渲染目标坑位
    currentWord.syllables.forEach((_, index) => {
        const zone = document.createElement("div");
        zone.className = "drop-zone";
        zone.dataset.index = index;
        
        // 拖拽悬停事件
        zone.addEventListener("dragover", (e) => {
            e.preventDefault();
            zone.classList.add("hovered");
        });
        zone.addEventListener("dragleave", () => {
            zone.classList.remove("hovered");
        });
        
        // 放置事件
        zone.addEventListener("drop", (e) => {
            e.preventDefault();
            zone.classList.remove("hovered");
            handleDrop(e, index, zone);
        });
        
        dropZonesContainer.appendChild(zone);
    });

    // 渲染底部可拖拽的音节（打乱顺序）
    const shuffledSyllables = [...currentWord.syllables].sort(() => Math.random() - 0.5);
    
    shuffledSyllables.forEach((syllable) => {
        const item = document.createElement("div");
        item.className = "draggable-item";
        item.textContent = syllable;
        item.draggable = true;
        
        // 拖拽开始事件
        item.addEventListener("dragstart", (e) => {
            item.classList.add("dragging");
            e.dataTransfer.setData("text/plain", syllable);
            // 记录是从哪个槽位拖走的（如果是重新拖拽的话）
            if (item.dataset.originIndex !== undefined) {
                userAnswers[item.dataset.originIndex] = null;
            }
        });
        
        item.addEventListener("dragend", () => {
            item.classList.remove("dragging");
        });
        
        dragPool.appendChild(item);
    });
}

// ==========================================
// 3. 处理拖拽放置与退回
// ==========================================
function handleDrop(e, zoneIndex, zoneElement) {
    const syllable = e.dataTransfer.getData("text/plain");
    
    // 如果这个坑位已经有东西了，不能放
    if (userAnswers[zoneIndex] !== null) return;
    
    // 填入答案
    userAnswers[zoneIndex] = syllable;
    zoneElement.textContent = syllable;
    zoneElement.style.borderColor = "#a8e6cf";
    zoneElement.style.background = "#e6fff2";
    
    // 让这个坑位变成可点击退回的
    zoneElement.style.cursor = "pointer";
    zoneElement.onclick = () => {
        // 只能点击取回还没被锁定的答案
        if(userAnswers[zoneIndex] !== null) {
            userAnswers[zoneIndex] = null;
            zoneElement.textContent = "";
            zoneElement.style.borderColor = "#ccc";
            zoneElement.style.background = "#fafafa";
            zoneElement.style.cursor = "default";
            zoneElement.onclick = null;

            // 把底部的方块恢复显示
            const items = Array.from(dragPool.children);
            const targetItem = items.find(el => el.textContent === syllable && el.classList.contains('used'));
            if (targetItem) {
                targetItem.classList.remove('used');
                targetItem.style.display = 'flex';
            }
        }
    };

    // 从池子里删除被拖走的块
    const items = Array.from(dragPool.children);
    const targetItem = items.find(el => el.textContent === syllable && !el.classList.contains('used'));
    if (targetItem) {
        targetItem.classList.add('used');
        targetItem.style.display = 'none';
    }

    // 检查是否全部填满
    if (!userAnswers.includes(null)) {
        checkAnswer();
    }
}

// ==========================================
// 4. 判断答案（全新特效版）
// ==========================================
function checkAnswer() {
    const userString = userAnswers.join("");
    
    if (userString === currentWord.word) {
        // ✅ 答对了：播放撒花和文字特效
        playSuccessEffect();
        
        // 延迟显示下一关按钮
        setTimeout(() => {
            nextBtn.style.display = "inline-block";
        }, 1000);

    } else {
        // ❌ 答错了：播放抖动特效
        playErrorEffect();
    }
}

// 播放答对特效
function playSuccessEffect() {
    // 1. 弹出大字
    showFeedbackText("太棒啦！🌟", "#2ecc71");
    
    // 2. 满屏撒花
    const colors = ['#ff9a9e', '#fecfef', '#a1c4fd', '#a8e6cf', '#ffd3b6'];
    
    for (let i = 0; i < 50; i++) {
        const confetti = document.createElement("div");
        confetti.classList.add("confetti");
        
        // 随机颜色
        confetti.style.backgroundColor = colors[Math.floor(Math.random() * colors.length)];
        
        // 随机初始位置 (横向随机，纵向在屏幕最上方)
        confetti.style.left = Math.random() * 100 + "vw";
        confetti.style.top = "-10px";
        
        // 随机形状（圆形或方形）
        if (Math.random() > 0.5) confetti.style.borderRadius = "50%";
        
        // 随机下落时间 (1.5秒到3秒之间)
        confetti.style.animationDuration = (Math.random() * 1.5 + 1.5) + "s";
        
        // 随机横向偏移延迟
        confetti.style.animationDelay = (Math.random() * 0.5) + "s";

        document.body.appendChild(confetti);

        // 动画结束后移除元素，防止页面卡顿
        setTimeout(() => {
            confetti.remove();
        }, 3500);
    }
}

// 播放答错特效
function playErrorEffect() {
    showFeedbackText("再想想哦❌", "#e74c3c");
    
    // 给拼写框加上抖动效果
    const dropArea = document.getElementById("drop-zones");
    dropArea.classList.add("shake-effect");
    
    // 0.5秒后移除抖动类，并清空错误答案让用户重试
    setTimeout(() => {
        dropArea.classList.remove("shake-effect");
        
        // 清空坑位并重置拖拽块
        setTimeout(() => {
            loadQuestion(); 
        }, 300);
    }, 500);
}

// 辅助函数：显示屏幕中央文字
function showFeedbackText(text, color) {
    const el = document.createElement("div");
    el.className = "feedback-text";
    el.textContent = text;
    el.style.color = color;
    document.body.appendChild(el);

    // 触发 CSS 动画
    setTimeout(() => el.classList.add("show"), 10);

    // 1.5秒后自动消失并销毁
    setTimeout(() => {
        el.classList.remove("show");
        setTimeout(() => el.remove(), 400); 
    }, 1500);
}

// ... 剩下的播放音频按钮、点击下一关、启动游戏等代码保持不变 ...

// 播放音频按钮
playAudioBtn.addEventListener("click", () => {
    // 1. 如果有上传的音频，直接播放
    if (audioPlayer.src && audioPlayer.src !== window.location.href) {
        audioPlayer.play();
        playAudioBtn.textContent = "🔊 播放中...";
        audioPlayer.onended = () => { playAudioBtn.textContent = "🔊 听发音"; };
        return;
    }

    // 2. 如果没有上传音频，使用浏览器自带的语音合成（极速兜底）
    if ('speechSynthesis' in window) {
        // 先停掉可能正在播放的语音，防止重叠
        window.speechSynthesis.cancel(); 
        
        const utterance = new SpeechSynthesisUtterance(currentWord.word);
        
        // 🔥 优化发音（找最好听的音色，放慢语速）
        const voices = window.speechSynthesis.getVoices();
        let bestVoice = voices.find(v => v.name.includes('Jenny') && v.lang === 'en-US') || 
                        voices.find(v => v.lang === 'en-US' && v.name.includes('Samantha')) ||
                        voices.find(v => v.lang === 'en-US');
        if (bestVoice) utterance.voice = bestVoice;
        
        utterance.rate = 0.85; // 语速稍微慢一点，适合小孩
        utterance.pitch = 1.1; // 音调稍微高一点，听起来更活泼

        // 按钮状态变化
        playAudioBtn.textContent = "🗣️ 正在发音...";
        
        utterance.onend = () => { playAudioBtn.textContent = "🔊 听发音"; };
        utterance.onerror = () => { playAudioBtn.textContent = "🔊 听发音"; };

        window.speechSynthesis.speak(utterance);
    } else {
        alert("您的浏览器不支持语音播放");
    }
});

//找最好的英文发音
function getBestEnglishVoice() {
    const voices = window.speechSynthesis.getVoices();
    // 优先找微软的 Jenny 或者 苹果的 Samantha（这俩是公认最好听的）
    let voice = voices.find(v => v.name.includes('Jenny') && v.lang === 'en-US');
    if (!voice) voice = voices.find(v => v.name.includes('Samantha') && v.lang === 'en-US');
    if (!voice) voice = voices.find(v => v.lang === 'en-US');
    return voice || voices[0];
}

// 点击下一关
nextBtn.addEventListener("click", () => {
    const currentUser = sessionStorage.getItem("currentUser");
    
    // 通知后端完成
    fetch('/api/submit_task', {
        method: 'POST',
        headers: { "Content-Type": "application/x-www-form-urlencoded; charset=utf-8" },
        body: 'name=' + encodeURIComponent(currentUser) + '&word_id=' + currentWord.word_id
    }).then(res => res.text()).then(data => {
        console.log("后端回复:", data);
    });

    currentIndex++;
    loadQuestion();
});

// 启动游戏
initGame();