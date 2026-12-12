#ifndef LOG_H
#define LOG_H
#ifdef __cplusplus
extern "C" {
#endif

#ifndef NDEBUG
    #define LOG_TRACE(...) __log_trace(__VA_ARGS__);
    #define LOG_DEBUG(...) __log_debug(__VA_ARGS__);
    #define LOG_INFO(...)  __log_info(__VA_ARGS__);
    #define LOG_WARN(...)  __log_warn(__VA_ARGS__);
#else
    #define LOG_TRACE(...)
    #define LOG_DEBUG(...)
    #define LOG_INFO(...)
    #define LOG_WARN(...)
#endif

#define LOG_ERROR(...)    __log_error(__VA_ARGS__);
#define LOG_CRITICAL(...) __log_critical(__VA_ARGS__);

void __log_debug(const char *format, ...);
void __log_info(const char *format, ...);
void __log_warn(const char *format, ...);
void __log_error(const char *format, ...);
void __log_critical(const char *format, ...);

#ifdef __cplusplus
}
#endif
#endif // LOG_H
