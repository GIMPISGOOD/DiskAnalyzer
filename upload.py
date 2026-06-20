import os
import re

TREE_TEXT = """\
DiskAnalyzer/
├── CMakeLists.txt          # 构建脚本
└── src/
    ├── main.cpp            # 入口，CLI解析与调度
    ├── Common.h            # 公共数据结构定义
    ├── HashUtils.h         # 哈希工具声明
    ├── HashUtils.cpp       # Windows CNG MD5实现
    ├── FileScanner.h       # 目录扫描声明
    ├── FileScanner.cpp     # 高效目录遍历实现
    ├── DuplicateFinder.h   # 查重逻辑声明
    └── DuplicateFinder.cpp # 分层过滤与多线程查重实现
"""

def parse_line(line):
    # 移除注释 (# 及之后，但假设文件名无 #)
    line = re.sub(r'\s*#.*$', '', line)
    if not line.strip():
        return None
    # 计算缩进层级：将树形符号转换为空格计算
    # 每4个字符宽度算一级
    indent = 0
    pos = 0
    while pos < len(line):
        if line.startswith('│   ', pos):
            indent += 1
            pos += 4
        elif line.startswith('    ', pos):
            indent += 1
            pos += 4
        else:
            break
    # 名称部分
    name_part = line[pos:]
    if name_part.startswith('├── ') or name_part.startswith('└── '):
        name_part = name_part[4:]
    name = name_part.strip()
    if not name:
        return None
    is_dir = name.endswith('/')
    name = name.rstrip('/')
    return indent, name, is_dir

def create_from_text(text):
    lines = text.strip().splitlines()
    entries = []
    for line in lines:
        res = parse_line(line)
        if res:
            entries.append(res)
    if not entries:
        print("No valid entries.")
        return
    # 第一项应为根目录
    root_indent, root_name, root_is_dir = entries[0]
    if not root_is_dir:
        print("Root must be a directory (end with /).")
        return
    base_path = root_name
    os.makedirs(base_path, exist_ok=True)
    print(f"CREATED DIR: {base_path}")
    dir_stack = [base_path]  # 路径栈
    for indent, name, is_dir in entries[1:]:
        # 调整栈深，根栈深=1，子项indent应为1（若为0则强制为1）
        if indent == 0:
            indent = 1
        while len(dir_stack) > indent:
            dir_stack.pop()
        if len(dir_stack) < indent:
            print(f"Warning: skip '{name}' due to missing parent directory.")
            continue
        parent = os.path.join(*dir_stack)
        full_path = os.path.join(parent, name)
        if is_dir:
            os.makedirs(full_path, exist_ok=True)
            print(f"CREATED DIR: {full_path}")
            dir_stack.append(name)
        else:
            os.makedirs(parent, exist_ok=True)
            with open(full_path, 'w') as f:
                pass  # 创建空文件
            print(f"CREATED FILE: {full_path}")

if __name__ == '__main__':
    create_from_text(TREE_TEXT)