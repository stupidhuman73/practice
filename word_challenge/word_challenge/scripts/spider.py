import requests
import os
import sys
import json
import shutil # 🔥 引入清理文件夹的库

def download_icons8_images(word):
    temp_dir = "www/temp_images"
    
    # 🔥 每次爬取前，彻底清空临时文件夹
    if os.path.exists(temp_dir):
        shutil.rmtree(temp_dir)
    os.makedirs(temp_dir, exist_ok=True)
    
    json_path = os.path.join(temp_dir, "latest_result.json")
    saved_paths = []
    formatted_word = word.lower().replace(" ", "-")
    
    styles = ["color", "ios", "fluency", "3d-fluency", "plasticine"]
    headers = {"User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64)"}
    
    for style in styles:
        image_url = f"https://img.icons8.com/{style}/96/{formatted_word}.png"
        try:
            response = requests.get(image_url, headers=headers, timeout=5)
            if response.status_code == 200:
                filename = f"{word}_{style}.png"
                save_path = os.path.join(temp_dir, filename)
                with open(save_path, 'wb') as f:
                    f.write(response.content)
                saved_paths.append(f"/temp_images/{filename}")
                print(f"✅ 成功: {style}")
        except Exception as e:
            print(f"❌ 异常: {e}")

    with open(json_path, "w", encoding="utf-8") as f:
        json.dump(saved_paths, f)

if __name__ == "__main__":
    if len(sys.argv) > 1:
        download_icons8_images(sys.argv[1])