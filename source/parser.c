#include <stdio.h>
#include <string.h>
#include "cJSON.h"
#include "project.h"

static int guess_problem_score(const char *index) {
    if (index == NULL || index[0] == '\0') return 0;

    if (index[0] == 'A') return 500;
    if (index[0] == 'B') return 1000;
    if (index[0] == 'C') return 1500;
    if (index[0] == 'D') return 2000;
    if (index[0] == 'E') return 2500;
    if (index[0] == 'F') return 3000;
    return 1200;
}

static CFContest* find_contest(CFUser *user, int contest_id) {
    for (int i = 0; i < user->totalContests && i < MAX_CONTESTS; i++) {
        if (user->history[i].contestId == contest_id) {
            return &user->history[i];
        }
    }
    return NULL;
}

static int has_problem(CFProblemBrief problems[], int count, const char *index) {
    for (int i = 0; i < count; i++) {
        if (strcmp(problems[i].index, index) == 0) {
            return 1;
        }
    }
    return 0;
}

static void add_problem(CFProblemBrief problems[], int *count, const char *index, const char *name, int rating, int score) {
    if (*count >= MAX_CONTEST_PROBLEMS || has_problem(problems, *count, index)) return;

    strcpy(problems[*count].index, index);
    if (name) {
        snprintf(problems[*count].name, sizeof(problems[*count].name), "%s", name);
    }
    problems[*count].rating = rating;
    problems[*count].score = score;
    (*count)++;
}

static int solved_problem_exists(CFUser *user, const char *key) {
    for (int i = 0; i < user->solvedProblemCount; i++) {
        if (strcmp(user->solvedProblems[i].key, key) == 0) {
            return 1;
        }
    }
    return 0;
}

static void add_solved_problem(CFUser *user, int contest_id, const char *index, const char *name, int rating, int score, long long accepted_time) {
    if (user->solvedProblemCount >= MAX_SOLVED_PROBLEMS) return;

    char key[64];
    snprintf(key, sizeof(key), "%d-%s", contest_id, index);
    if (solved_problem_exists(user, key)) return;

    CFSolvedProblem *problem = &user->solvedProblems[user->solvedProblemCount];
    strcpy(problem->key, key);
    strcpy(problem->index, index);
    if (name) {
        snprintf(problem->name, sizeof(problem->name), "%s", name);
    }
    problem->contestId = contest_id;
    problem->rating = rating;
    problem->score = score;
    problem->acceptedTimeSeconds = accepted_time;
    user->solvedProblemCount++;
}

// 解析用户的基本信息
void parse_user_json(const char *json_str, CFUser *user) {
    cJSON *json = cJSON_Parse(json_str);
    if (json == NULL) return;

    cJSON *status = cJSON_GetObjectItem(json, "status");
    if (status && strcmp(status->valuestring, "OK") == 0) {
        cJSON *result = cJSON_GetObjectItem(json, "result");
        if (result && cJSON_IsArray(result)) {
            cJSON *user_obj = cJSON_GetArrayItem(result, 0);
            
            cJSON *handle = cJSON_GetObjectItem(user_obj, "handle");
            if (handle) strcpy(user->handle, handle->valuestring);
            
            cJSON *rating = cJSON_GetObjectItem(user_obj, "rating");
            if (rating) user->rating = rating->valueint;
            
            cJSON *maxRating = cJSON_GetObjectItem(user_obj, "maxRating");
            if (maxRating) user->maxRating = maxRating->valueint;
            
            cJSON *rank = cJSON_GetObjectItem(user_obj, "rank");
            if (rank) strcpy(user->rank, rank->valuestring);

            cJSON *avatar = cJSON_GetObjectItem(user_obj, "titlePhoto");
            if (avatar) strcpy(user->avatar, avatar->valuestring);
        }
    }
    cJSON_Delete(json);
}

// 解析每场比赛的 rating 变化
void parse_rating_json(const char *json_str, CFUser *user) {
    cJSON *json = cJSON_Parse(json_str);
    if (json == NULL) return;

    cJSON *status = cJSON_GetObjectItem(json, "status");
    if (status && strcmp(status->valuestring, "OK") == 0) {
        cJSON *result = cJSON_GetObjectItem(json, "result");
        if (result && cJSON_IsArray(result)) {
            int contest_count = cJSON_GetArraySize(result);
            if (contest_count > MAX_CONTESTS) {
                contest_count = MAX_CONTESTS;
            }
            user->totalContests = contest_count;

            for (int i = 0; i < contest_count; i++) {
                cJSON *item = cJSON_GetArrayItem(result, i);
                
                cJSON *contestName = cJSON_GetObjectItem(item, "contestName");
                if (contestName) strcpy(user->history[i].contestName, contestName->valuestring);

                cJSON *contestId = cJSON_GetObjectItem(item, "contestId");
                if (contestId) user->history[i].contestId = contestId->valueint;

                cJSON *rank = cJSON_GetObjectItem(item, "rank");
                if (rank) user->history[i].rank = rank->valueint;

                cJSON *oldRating = cJSON_GetObjectItem(item, "oldRating");
                if (oldRating) user->history[i].oldRating = oldRating->valueint;

                cJSON *newRating = cJSON_GetObjectItem(item, "newRating");
                if (newRating) user->history[i].newRating = newRating->valueint;

                cJSON *updateTime = cJSON_GetObjectItem(item, "ratingUpdateTimeSeconds");
                if (updateTime) user->history[i].updateTimeSeconds = updateTime->valueint;
            }
        }
    }
    cJSON_Delete(json);
}

// contest.list 里面有比赛开始时间和时长，拿来补到比赛记录里
void parse_contest_list_json(const char *json_str, CFUser *user) {
    cJSON *json = cJSON_Parse(json_str);
    if (json == NULL) return;

    cJSON *status = cJSON_GetObjectItem(json, "status");
    if (status && strcmp(status->valuestring, "OK") == 0) {
        cJSON *result = cJSON_GetObjectItem(json, "result");
        if (result && cJSON_IsArray(result)) {
            int contest_count = cJSON_GetArraySize(result);

            for (int i = 0; i < contest_count; i++) {
                cJSON *item = cJSON_GetArrayItem(result, i);
                cJSON *contestId = cJSON_GetObjectItem(item, "id");
                if (!contestId) continue;

                CFContest *contest = find_contest(user, contestId->valueint);
                if (contest == NULL) continue;

                cJSON *startTime = cJSON_GetObjectItem(item, "startTimeSeconds");
                if (startTime) contest->startTimeSeconds = startTime->valueint;

                cJSON *duration = cJSON_GetObjectItem(item, "durationSeconds");
                if (duration) contest->durationSeconds = duration->valueint;
            }
        }
    }

    cJSON_Delete(json);
}

// 解析提交记录，顺便算一下哪些题是赛后补的
void parse_submissions_and_match(const char *json_str, CFUser *user) {
    cJSON *json = cJSON_Parse(json_str);
    if (json == NULL) return;

    cJSON *status = cJSON_GetObjectItem(json, "status");
    if (status && strcmp(status->valuestring, "OK") == 0) {
        cJSON *result = cJSON_GetObjectItem(json, "result");
        if (result && cJSON_IsArray(result)) {
            int sub_count = cJSON_GetArraySize(result);

            // 一条一条看提交记录
            for (int i = 0; i < sub_count; i++) {
                cJSON *item = cJSON_GetArrayItem(result, i);
                
                // 没通过的提交不算
                cJSON *verdict = cJSON_GetObjectItem(item, "verdict");
                if (!verdict || strcmp(verdict->valuestring, "OK") != 0) continue;

                cJSON *contestIdObj = cJSON_GetObjectItem(item, "contestId");
                if (!contestIdObj) continue;
                int sub_contestId = contestIdObj->valueint;

                cJSON *creationTimeObj = cJSON_GetObjectItem(item, "creationTimeSeconds");
                if (!creationTimeObj) continue;
                long long sub_time = creationTimeObj->valueint;

                cJSON *problem = cJSON_GetObjectItem(item, "problem");
                if (!problem) continue;
                cJSON *indexObj = cJSON_GetObjectItem(problem, "index");
                if (!indexObj) continue;
                char *prob_index = indexObj->valuestring;

                cJSON *nameObj = cJSON_GetObjectItem(problem, "name");
                char *prob_name = nameObj ? nameObj->valuestring : "";

                cJSON *ratingObj = cJSON_GetObjectItem(problem, "rating");
                int prob_rating = ratingObj ? ratingObj->valueint : 0;
                int prob_score = guess_problem_score(prob_index);
                cJSON *pointsObj = cJSON_GetObjectItem(problem, "points");
                if (pointsObj) {
                    prob_score = (int)(pointsObj->valuedouble + 0.5);
                }

                cJSON *author = cJSON_GetObjectItem(item, "author");
                char *participantType = "";
                if (author) {
                    cJSON *pType = cJSON_GetObjectItem(author, "participantType");
                    if (pType) participantType = pType->valuestring;
                }

                add_solved_problem(user, sub_contestId, prob_index, prob_name, prob_rating, prob_score, sub_time);

                CFContest *contest = find_contest(user, sub_contestId);
                if (contest) {
                    long long end_time = contest->updateTimeSeconds;
                    if (contest->startTimeSeconds > 0 && contest->durationSeconds > 0) {
                        end_time = contest->startTimeSeconds + contest->durationSeconds;
                    }

                    // practice 或者晚于比赛结束时间，就当作赛后补题
                    if (strcmp(participantType, "PRACTICE") == 0 || sub_time > end_time) {
                        add_problem(contest->upsolveProblems, &contest->upsolveCount, prob_index, prob_name, prob_rating, prob_score);
                    } else {
                        int old_count = contest->passedCount;
                        add_problem(contest->passedProblems, &contest->passedCount, prob_index, prob_name, prob_rating, prob_score);
                        if (contest->passedCount > old_count) {
                            contest->contestScore += prob_score;
                        }
                    }
                }
            }
        }
    }
    cJSON_Delete(json);
}
