import csv
import random
import string

# 生成随机字符串
def random_string(length, prefix="", suffix=""):
    chars = string.ascii_uppercase + string.digits + string.ascii_lowercase
    return prefix + ''.join(random.choice(chars) for _ in range(length - len(prefix) - len(suffix))) + suffix

# 生成随机价格
def random_price():
    return round(random.uniform(0.99, 99.99), 2)

# 生成数据
def generate_item_data(num_rows=100000):
    header = ["i_id", "i_name", "i_price", "i_im_id", "i_data"]
    
    with open('item.csv', 'w', newline='') as f:
        writer = csv.writer(f)
        writer.writerow(header)
        
        for i in range(1, num_rows + 1):
            # 10% 的概率添加 ORIGINAL 标记
            original_tag = "ORIGINAL" if random.random() < 0.1 else ""
            
            row = [
                i,  # i_id
                random_string(24),  # i_name (24字符)
                random_price(),  # i_price
                random.randint(1, 10000),  # i_im_id
                random_string(50, prefix=original_tag)  # i_data (50字符)
            ]
            writer.writerow(row)
            if i % 10000 == 0:
                print(f"已生成 {i} 行数据")

if __name__ == "__main__":
    generate_item_data(100000)
    print("item.csv 文件生成完成，包含 100,000 行数据")