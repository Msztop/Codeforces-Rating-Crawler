#include <stdio.h>
#include <string.h>
#include <time.h>
#include "project.h"

// 按 Codeforces 的 rating 大概分一下颜色
void get_rank_color(int rating, char *color_buffer) {
    if (rating >= 3000) strcpy(color_buffer, "红色 (Legendary)");
    else if (rating >= 2400) strcpy(color_buffer, "红色");
    else if (rating >= 2100) strcpy(color_buffer, "紫色");
    else if (rating >= 1900) strcpy(color_buffer, "紫色");
    else if (rating >= 1600) strcpy(color_buffer, "蓝色");
    else if (rating >= 1400) strcpy(color_buffer, "青色");
    else if (rating >= 1200) strcpy(color_buffer, "绿色");
    else strcpy(color_buffer, "灰色");
}

// 这个函数现在用得不多，先留着，方便以后做表格记录
void save_user_to_csv(const CFUser *user) {
    FILE *fp = fopen("user_record.csv", "a");
    if (fp == NULL) {
        printf("[错误] 无法创建 CSV 文件\n");
        return;
    }
    fprintf(fp, "%s,%d,%d,%s\n", user->handle, user->rating, user->maxRating, user->rank);
    fclose(fp);
    printf("[系统] 数据已存入 user_record.csv\n");
}

// 看 user_list.js 里有没有这个用户，避免重复写进去
int is_user_in_list(const char *handle) {
    FILE *fp = fopen("user_list.js", "r");
    if (fp == NULL) return 0;
    
    char line[256];
    char search_str[128];
    snprintf(search_str, sizeof(search_str), "'%s'", handle);
    
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, search_str) != NULL) {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

// 把时间戳转成比较好看的时间
void format_timestamp(long long timestamp, char *output, size_t max_len) {
    time_t raw_time = (time_t)timestamp;
    struct tm *time_info = localtime(&raw_time);
    if (time_info) {
        strftime(output, max_len, "%Y-%m-%d %H:%M", time_info);
    } else {
        strcpy(output, "--");
    }
}

void write_js_string(FILE *fp, const char *text) {
    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] == '\\' || text[i] == '\'') {
            fputc('\\', fp);
        }
        fputc(text[i], fp);
    }
}

void write_problem_array(FILE *fp, const CFProblemBrief problems[], int count) {
    fprintf(fp, "[");
    for (int i = 0; i < count; i++) {
        fprintf(fp, "{index:'");
        write_js_string(fp, problems[i].index);
        fprintf(fp, "',name:'");
        write_js_string(fp, problems[i].name);
        fprintf(fp, "',score:%d,rating:%d}%s",
                problems[i].score,
                problems[i].rating,
                (i == count - 1) ? "" : ",");
    }
    fprintf(fp, "]");
}

void generate_web_data(const CFUser *user) {
    char filename[128];
    snprintf(filename, sizeof(filename), "data_%s.js", user->handle);
    
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) return;

    fprintf(fp, "var currentCfData = {\n");
    fprintf(fp, "  handle: '%s',\n", user->handle);
    fprintf(fp, "  rating: %d,\n", user->rating);
    fprintf(fp, "  maxRating: %d,\n", user->maxRating);
    fprintf(fp, "  rank: '%s',\n", user->rank);
    fprintf(fp, "  color: '%s',\n", user->color);
    fprintf(fp, "  avatar: '%s',\n", user->avatar);
    fprintf(fp, "  totalContests: %d,\n", user->totalContests);
    fprintf(fp, "  recentContests180: %d,\n", user->recentContests180);
    fprintf(fp, "  recentMaxRating180: %d,\n", user->recentMaxRating180);
    
    // 比赛历史写成 js 数组，网页直接加载这个文件
    fprintf(fp, "  history: [\n");
    for (int i = 0; i < user->totalContests; i++) {
        char time_str[64];
        format_timestamp(user->history[i].updateTimeSeconds, time_str, sizeof(time_str));

        fprintf(fp, "    {\n");
        fprintf(fp, "      contestName: '");
        write_js_string(fp, user->history[i].contestName);
        fprintf(fp, "',\n");
        fprintf(fp, "      contestTime: '%s',\n", time_str);
        fprintf(fp, "      rank: %d,\n", user->history[i].rank);
        fprintf(fp, "      oldRating: %d,\n", user->history[i].oldRating);
        fprintf(fp, "      newRating: %d,\n", user->history[i].newRating);
        fprintf(fp, "      contestScore: %d,\n", user->history[i].contestScore);
        fprintf(fp, "      upsolveCount: %d,\n", user->history[i].upsolveCount);
        
        fprintf(fp, "      passedProblems: ");
        write_problem_array(fp, user->history[i].passedProblems, user->history[i].passedCount);
        fprintf(fp, ",\n");

        fprintf(fp, "      upsolveProblems: ");
        write_problem_array(fp, user->history[i].upsolveProblems, user->history[i].upsolveCount);
        fprintf(fp, "\n");

        fprintf(fp, "    }%s\n", (i == user->totalContests - 1) ? "" : ",");
    }
    fprintf(fp, "  ],\n");

    fprintf(fp, "  solvedProblems: [\n");
    for (int i = 0; i < user->solvedProblemCount; i++) {
        fprintf(fp, "    {key:'");
        write_js_string(fp, user->solvedProblems[i].key);
        fprintf(fp, "',index:'");
        write_js_string(fp, user->solvedProblems[i].index);
        fprintf(fp, "',name:'");
        write_js_string(fp, user->solvedProblems[i].name);
        fprintf(fp, "',contestId:%d,rating:%d,score:%d,acceptedTimeSeconds:%lld}%s\n",
                user->solvedProblems[i].contestId,
                user->solvedProblems[i].rating,
                user->solvedProblems[i].score,
                user->solvedProblems[i].acceptedTimeSeconds,
                (i == user->solvedProblemCount - 1) ? "" : ",");
    }
    fprintf(fp, "  ]\n");
    fprintf(fp, "};\n");
    fclose(fp);

    // 顺手把用户加到下拉框名单里
    if (!is_user_in_list(user->handle)) {
        FILE *f_list = fopen("user_list.js", "a");
        if (f_list) {
            fprintf(f_list, "if(!userList.includes('%s')) { userList.push('%s'); }\n", user->handle, user->handle);
            fclose(f_list);
        }
    }
}

// 统计最近 180 天内打了几场，以及这段时间最高到多少
void calculate_180_days_stats(CFUser *user) {
    time_t now = time(NULL);
    long long seconds_180_days = 180LL * 24LL * 3600LL;
    long long threshold_time = (long long)now - seconds_180_days;

    user->recentContests180 = 0;
    user->recentMaxRating180 = 0;

    for (int i = 0; i < user->totalContests; i++) {
        if (user->history[i].updateTimeSeconds >= threshold_time) {
            user->recentContests180++;
            
            if (user->history[i].newRating > user->recentMaxRating180) {
                user->recentMaxRating180 = user->history[i].newRating;
            }
        }
    }
}
