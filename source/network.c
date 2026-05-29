#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include "project.h"

// curl 每收到一段内容就会调用这个函数，我把它们接成一个字符串
static size_t write_to_string(void *ptr, size_t size, size_t nmemb, void *userdata) {
    size_t total_size = size * nmemb;
    ApiResponse *response = (ApiResponse *)userdata;

    // 多出来的数据要接在原来的后面，所以这里重新申请大一点的空间
    char *new_ptr = realloc(response->data, response->length + total_size + 1);
    if (new_ptr == NULL) return 0;

    response->data = new_ptr;
    memcpy(&(response->data[response->length]), ptr, total_size);
    response->length += total_size;
    response->data[response->length] = '\0';

    return total_size;
}

char* fetch_data_from_url(const char* url) {
    CURL *curl_handle = curl_easy_init();
    ApiResponse response = {malloc(1), 0};
    if (response.data == NULL) return NULL;
    response.data[0] = '\0';

    if (curl_handle == NULL) {
        free(response.data);
        return NULL;
    }

    curl_easy_setopt(curl_handle, CURLOPT_URL, url);
    curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, write_to_string);
    curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, &response);
    // 有些网站会看 User-Agent，写一个普通一点的就行
    curl_easy_setopt(curl_handle, CURLOPT_USERAGENT, "MyPersonalCrawler/1.0");

    CURLcode res = curl_easy_perform(curl_handle);
    
    if (res != CURLE_OK) {
        printf("[系统提示] 联网失败：%s\n", curl_easy_strerror(res));
        curl_easy_cleanup(curl_handle);
        free(response.data);
        return NULL;
    }
    curl_easy_cleanup(curl_handle);

    return response.data;
}
