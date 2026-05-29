# Codeforces Rating Crawler

这是我的 C 语言课程大作业项目，用来查询 Codeforces 选手数据，并生成一个简单的网页看板。程序主要做了这几件事：

- 通过 Codeforces API 获取用户基本信息、rating 变化、比赛列表和提交记录
- 统计最近 180 天参赛情况、最高 rating、比赛历史和赛后补题数量
- 把整理后的数据保存成网页可以直接读取的 JavaScript 文件
- 用网页页面展示 rating 曲线、题目难度分布和比赛明细

## 目录

```text
source/  C 语言源代码
web/     网页展示文件和几份示例数据
```

## 编译运行

项目依赖 `libcurl` 和 `cJSON`。`cJSON.c`、`cJSON.h` 已经放在 `source` 目录里了。

在 macOS 或 Linux 里可以直接编译：

```bash
make
```

也可以手动编译：

```bash
clang source/main.c source/network.c source/parser.c source/process.c source/cJSON.c -lcurl -o my_crawler
```

运行时建议在 `web` 目录下执行程序，这样新生成的数据文件会直接放到网页目录里：

```bash
cd web
../my_crawler
```

程序会提示输入 Codeforces ID，例如 `tourist`、`Petr`、`Um_nik` 等。

## 查看网页

运行程序生成数据后，打开：

```text
web/index.html
```

网页会读取 `user_list.js` 和对应的 `data_*.js` 文件，展示选手信息、rating 曲线、通过题目难度分布和比赛记录。

## 说明

这个项目主要是课程作业用途，重点放在 C 语言联网请求、JSON 解析、数据整理和简单可视化展示上。Codeforces API 偶尔可能因为网络或访问频率原因请求失败，重新运行一般就可以。
