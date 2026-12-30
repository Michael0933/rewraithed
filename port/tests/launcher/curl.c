/* A libcurl.so.4 for the launcher's test. The last part of a URL is the name of a file in the
 * folder CURL_ANSWERS, which is the answer. No file: 404. As on GitHub, a download is behind a redirect.
 * More files with that name change the answer:
 *   .redirect   the address that the answer goes to
 *   .hang       after this number of bytes, wait until the file is gone. Meanwhile there is a file "waits".
 *   .whole      the server gives the whole file and not a part
 * The file "requests" gets each URL, "ranges" each part, and "sent" the number of bytes of the last answer. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static __thread struct
{
    char url[2400];
    size_t (*write)(char *, size_t, size_t, void *);
    void *to;
    long follow, redirects, status, first, last;
    int badHeader;
} request;

void *curl_easy_init(void)
{
    memset(&request, 0, sizeof(request));
    request.redirects = 3;      /* HTTP and HTTPS */
    return &request;
}

int curl_easy_setopt(void *easy, int option, ...)
{
    va_list args;

    (void)easy;
    va_start(args, option);
    switch (option)
    {
    case 10002: snprintf(request.url, sizeof(request.url), "%s", va_arg(args, const char *)); break;
    case 20011: request.write = va_arg(args, size_t (*)(char *, size_t, size_t, void *)); break;
    case 10001: request.to = va_arg(args, void *); break;
    case 52: request.follow = va_arg(args, long); break;
    case 182: request.redirects = va_arg(args, long); break;
    }
    va_end(args);
    return 0;
}

static FILE *answer(const char *kind, const char *mode)
{
    char path[4096];

    snprintf(path, sizeof(path), "%s%s%s", getenv("CURL_ANSWERS"), strrchr(request.url, '/'), kind);
    return fopen(path, mode);
}

/* the number in a file, or -1 */
static long number(const char *kind)
{
    FILE *file = answer(kind, "rb");
    long value = -1;

    if (file)
    {
        value = fscanf(file, "%ld", &value) == 1 ? value : -1;
        fclose(file);
    }
    return value;
}

static void note(const char *name, const char *mode, const char *text)
{
    char path[4096];
    FILE *file;

    snprintf(path, sizeof(path), "%s/%s", getenv("CURL_ANSWERS"), name);
    if ((file = fopen(path, mode)))
    {
        fprintf(file, "%s\n", text);
        fclose(file);
    }
}

int curl_easy_perform(void *easy)
{
    char bytes[16384], text[32];
    long sent = 0, hang, left = -1;
    int result = 0;
    size_t n;
    FILE *file;

    (void)easy;
    note("requests", "ab", request.url);
    if ((file = answer(".redirect", "rb")) || strstr(request.url, "/download/"))
    {
        if (!request.follow)
        {
            request.status = 302;
            return 0;
        }
        if (file)
        {
            if (fscanf(file, "%2399s", request.url) != 1 || (!strncmp(request.url, "http:", 5) && !(request.redirects & 1)))
            {
                return 1;
            }
            fclose(file);
            note("requests", "ab", request.url);
        }
    }
    file = answer("", "rb");
    request.status = file ? request.badHeader ? 400 : 200 : 404;
    if (file && request.last && number(".whole") < 0)
    {
        snprintf(text, sizeof(text), "%ld-%ld", request.first, request.last);
        note("ranges", "ab", text);
        fseek(file, request.first, SEEK_SET);
        left = request.last + 1 - request.first;
        request.status = 206;
    }
    for (;;)
    {
        while ((hang = number(".hang")) >= 0 && sent >= hang)
        {
            note("waits", "wb", "");
            usleep(1000);
        }
        n = left < 0 || left > (long)sizeof(bytes) ? sizeof(bytes) : (size_t)left;
        if (!file || (n = fread(bytes, 1, n, file)) == 0)
        {
            break;
        }
        left -= left < 0 ? 0 : (long)n;
        sent += (long)n;
        if (request.write(bytes, 1, n, request.to) != n)
        {
            result = 23;
            break;
        }
    }
    if (file)
    {
        fclose(file);
    }
    snprintf(text, sizeof(text), "%ld", sent);
    note("sent", "wb", text);
    return result;
}

int curl_easy_getinfo(void *easy, int what, ...)
{
    va_list args;

    (void)easy;
    va_start(args, what);
    *va_arg(args, long *) = request.status;
    va_end(args);
    return 0;
}

void curl_easy_cleanup(void *easy) { (void)easy; }

/* curl puts the line end itself: one more ends the headers too early */
void *curl_slist_append(void *list, const char *header)
{
    (void)list;
    request.badHeader = strpbrk(header, "\r\n") != NULL;
    sscanf(header, "Range: bytes=%ld-%ld", &request.first, &request.last);
    return &request;
}

void curl_slist_free_all(void *list) { (void)list; }
