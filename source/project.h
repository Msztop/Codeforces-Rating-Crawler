#ifndef PROJECT_H
#define PROJECT_H

#include <stddef.h>

#define MAX_CONTESTS 500
#define MAX_CONTEST_PROBLEMS 64
#define MAX_SOLVED_PROBLEMS 3000

typedef struct {
    char *data;
    size_t length;
} ApiResponse;

typedef struct {
    char index[10];
    char name[128];
    int score;
    int rating;
} CFProblemBrief;

// 一场比赛里我需要保存的信息
typedef struct {
    char contestName[256];
    int contestId;
    int rank;
    int oldRating;
    int newRating;
    int contestScore;
    long long updateTimeSeconds; 
    
    long long startTimeSeconds;
    long long durationSeconds;
    CFProblemBrief passedProblems[MAX_CONTEST_PROBLEMS];  // 比赛时通过的题
    int passedCount;
    CFProblemBrief upsolveProblems[MAX_CONTEST_PROBLEMS]; // 比赛后补过的题
    int upsolveCount;
} CFContest;

typedef struct {
    char key[64];
    char index[10];
    char name[128];
    int contestId;
    int rating;
    int score;
    long long acceptedTimeSeconds;
} CFSolvedProblem;

// 一个用户的主要数据
typedef struct {
    char handle[64];
    int rating;
    int maxRating;
    char rank[64];
    char color[32];
    char avatar[256];          
    
    int totalContests;         
    int recentContests180;     
    int recentMaxRating180;    
    
    CFContest history[MAX_CONTESTS];    // 最多先存 500 场，够这个小项目用了
    CFSolvedProblem solvedProblems[MAX_SOLVED_PROBLEMS];
    int solvedProblemCount;
} CFUser;

// 函数声明放在这里，其他 .c 文件就都能用了
char* fetch_data_from_url(const char* url);
void parse_user_json(const char *json_str, CFUser *user);
void parse_rating_json(const char *json_str, CFUser *user);
void parse_contest_list_json(const char *json_str, CFUser *user);
void parse_submissions_and_match(const char *json_str, CFUser *user);
void calculate_180_days_stats(CFUser *user);               
void get_rank_color(int rating, char *color_buffer);
void save_user_to_csv(const CFUser *user);
void generate_web_data(const CFUser *user);

#endif
