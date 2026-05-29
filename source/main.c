#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "project.h"

int main() {
    char id[64];
    
    printf("==========================================\n");
    printf("        Codeforces 用户数据小工具\n");
    printf("==========================================\n");
    printf("请输入 Codeforces ID: ");
    if (scanf("%63s", id) != 1) return 1;

    // 用户基本资料
    char url_info[256];
    snprintf(url_info, sizeof(url_info), "https://codeforces.com/api/user.info?handles=%s", id);
    
    // 比赛 rating 变化
    char url_rating[256];
    snprintf(url_rating, sizeof(url_rating), "https://codeforces.com/api/user.rating?handle=%s", id);

    // 所有比赛列表，用来补比赛开始时间和时长
    char url_contests[256];
    snprintf(url_contests, sizeof(url_contests), "https://codeforces.com/api/contest.list");

    // 提交记录用来统计通过题目和补题。这里多取一些，但也不无限取，防止太慢。
    char url_status[256];
    snprintf(url_status, sizeof(url_status), "https://codeforces.com/api/user.status?handle=%s&from=1&count=10000", id);

    printf("\n[1/3] 正在从 Codeforces 获取数据...\n");
    char *json_info = fetch_data_from_url(url_info);
    char *json_rating = fetch_data_from_url(url_rating);
    char *json_contests = fetch_data_from_url(url_contests);
    char *json_status = fetch_data_from_url(url_status);

    if (json_info && json_rating && json_contests && json_status) {
        CFUser *myUser = calloc(1, sizeof(CFUser));
        if (myUser == NULL) {
            printf("\n[错误] 内存申请失败。\n");
            free(json_info);
            free(json_rating);
            free(json_contests);
            free(json_status);
            return 1;
        }

        printf("[2/3] 正在整理用户信息、比赛记录和提交记录...\n");
        parse_user_json(json_info, myUser);
        parse_rating_json(json_rating, myUser);
        parse_contest_list_json(json_contests, myUser);
        // 看哪些题是比赛后才补过的
        parse_submissions_and_match(json_status, myUser);

        if (strlen(myUser->handle) == 0) {
            printf("\n[提示] 找不到该用户，请检查 ID。\n");
        } else {
            printf("[3/3] 正在计算最近 180 天的数据...\n");
            get_rank_color(myUser->rating, myUser->color); 
            calculate_180_days_stats(myUser); 

            // 在终端里先简单打印一份结果
            printf("\n==========================================\n");
            printf("  选手 ID   : %s\n", myUser->handle);
            printf("  当前 Rating: %d (%s)\n", myUser->rating, myUser->color);
            printf("  比赛总次数: %d 场\n", myUser->totalContests);
            printf("------------------------------------------\n");
            printf("  [近180天统计报告]\n");
            printf("  参赛次数   : %d 场\n", myUser->recentContests180);
            printf("  最高等级分 : %d\n", myUser->recentMaxRating180);
            printf("==========================================\n");
            generate_web_data(myUser); 

            // 只展示最近几场，完整内容可以去网页里看
            if (myUser->totalContests > 0) {
                printf("\n【按时间由近到远展示比赛及补题情况】\n");
                int start = myUser->totalContests - 1;
                for (int i = start; i >= start - 2 && i >= 0; i--) {
                    printf(" 赛事名称: %s\n", myUser->history[i].contestName);
                    printf(" 比赛排名: %d | 分数变动: %d -> %d\n", 
                            myUser->history[i].rank, myUser->history[i].oldRating, myUser->history[i].newRating);
                    printf(" 赛后补题通过数: %d 题\n", myUser->history[i].upsolveCount);
                    printf(" ----------------------------------------\n");
                }
            }
        }

        free(myUser);
        free(json_info);
        free(json_rating);
        free(json_contests);
        free(json_status);
    } else {
        printf("\n[错误] 联网失败，请检查网络。\n");
        free(json_info);
        free(json_rating);
        free(json_contests);
        free(json_status);
    }

    return 0;
}
