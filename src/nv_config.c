#include "neutrino/nv_config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *trim(char *s) {
    char *end;
    while (*s == ' ' || *s == '\t' || *s == '\r') {
        s++;
    }
    end = s + strlen(s);
    while (end > s && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' || end[-1] == '\r')) {
        end--;
    }
    *end = '\0';
    return s;
}

static bool parse_bool(const char *value, bool fallback) {
    if (!value) return fallback;
    if (!strcmp(value, "1") || !strcmp(value, "true") || !strcmp(value, "yes") || !strcmp(value, "on")) return true;
    if (!strcmp(value, "0") || !strcmp(value, "false") || !strcmp(value, "no") || !strcmp(value, "off")) return false;
    return fallback;
}

static int parse_int(const char *value, int fallback) {
    if (!value) return fallback;
    return (int)strtol(value, NULL, 10);
}

static float parse_float(const char *value, float fallback) {
    if (!value) return fallback;
    return (float)strtod(value, NULL);
}

static nv_log_level parse_log_level(const char *value, nv_log_level fallback) {
    if (!value) return fallback;
    if (!strcmp(value, "trace")) return NV_LOG_TRACE;
    if (!strcmp(value, "debug")) return NV_LOG_DEBUG;
    if (!strcmp(value, "info")) return NV_LOG_INFO;
    if (!strcmp(value, "warn")) return NV_LOG_WARN;
    if (!strcmp(value, "error")) return NV_LOG_ERROR;
    if (!strcmp(value, "off")) return NV_LOG_OFF;
    return fallback;
}

nv_config nv_config_default(void) {
    nv_config config;
    memset(&config, 0, sizeof(config));
    config.title = "Neutrino";
    config.width = 1024;
    config.height = 768;
    config.resizable = true;
    config.visible = true;
    config.target_fps = NV_DEFAULT_TARGET_FPS;
    config.log_level = NV_LOG_INFO;
    config.font_path = NULL;
    config.font_size = 16.0f;
    config.config_path = NULL;
    config.user_data = NULL;
    config.extra = NULL;
    config.extra_count = 0;
    config.owned = NULL;
    config.owned_count = 0;
    return config;
}

static const char *config_own(nv_config *config, const char *str) {
    if (!str) return NULL;
    size_t len = strlen(str) + 1;
    char *copy = (char *)nv_alloc(len);
    if (!copy) return str;
    memcpy(copy, str, len);
    config->owned = (char **)nv_realloc(config->owned,
                                        (size_t)config->owned_count * sizeof(char *),
                                        (size_t)(config->owned_count + 1) * sizeof(char *));
    config->owned[config->owned_count++] = copy;
    return copy;
}

void nv_config_free(nv_config *config) {
    int i;
    if (!config) return;
    for (i = 0; i < config->owned_count; i++) {
        nv_free(config->owned[i], strlen(config->owned[i]) + 1);
    }
    if (config->owned) {
        nv_free(config->owned, (size_t)config->owned_count * sizeof(char *));
    }
    if (config->extra) {
        nv_free(config->extra, (size_t)config->extra_count * sizeof(nv_kv_pair));
    }
    config->owned = NULL;
    config->owned_count = 0;
    config->extra = NULL;
    config->extra_count = 0;
}

void nv_config_apply_default_allocator(nv_config *config) {
    memset(&config->allocator, 0, sizeof(config->allocator));
}

void nv_config_set_extra(nv_config *config, const char *key, const char *value) {
    int i;
    for (i = 0; i < config->extra_count; i++) {
        if (!strcmp(config->extra[i].key, key)) {
            config->extra[i].value = value;
            return;
        }
    }
    config->extra = (nv_kv_pair *)nv_realloc(config->extra, (size_t)config->extra_count * sizeof(nv_kv_pair), (size_t)(config->extra_count + 1) * sizeof(nv_kv_pair));
    config->extra[config->extra_count].key = key;
    config->extra[config->extra_count].value = value;
    config->extra_count++;
}

const char *nv_config_get_extra(const nv_config *config, const char *key) {
    int i;
    for (i = 0; i < config->extra_count; i++) {
        if (!strcmp(config->extra[i].key, key)) {
            return config->extra[i].value;
        }
    }
    return NULL;
}

bool nv_config_set(nv_config *config, const char *key, const char *value) {
    if (!key || !value) return false;
    if (!strcmp(key, "title")) { config->title = config_own(config, value); return true; }
    if (!strcmp(key, "width")) { config->width = parse_int(value, config->width); return true; }
    if (!strcmp(key, "height")) { config->height = parse_int(value, config->height); return true; }
    if (!strcmp(key, "resizable")) { config->resizable = parse_bool(value, config->resizable); return true; }
    if (!strcmp(key, "visible")) { config->visible = parse_bool(value, config->visible); return true; }
    if (!strcmp(key, "target_fps")) { config->target_fps = parse_int(value, config->target_fps); return true; }
    if (!strcmp(key, "log_level")) { config->log_level = parse_log_level(value, config->log_level); return true; }
    if (!strcmp(key, "font_path")) { config->font_path = config_own(config, value); return true; }
    if (!strcmp(key, "font_size")) { config->font_size = parse_float(value, config->font_size); return true; }
    if (!strcmp(key, "config_path")) { config->config_path = config_own(config, value); return true; }
    nv_config_set_extra(config, config_own(config, key), config_own(config, value));
    return true;
}

const char *nv_config_get(const nv_config *config, const char *key) {
    if (!key) return NULL;
    if (!strcmp(key, "title")) return config->title;
    if (!strcmp(key, "font_path")) return config->font_path;
    if (!strcmp(key, "config_path")) return config->config_path;
    return nv_config_get_extra(config, key);
}

bool nv_config_load_file(nv_config *config, const char *path) {
    FILE *file = fopen(path, "r");
    if (!file) {
        return false;
    }
    char line[1024];
    while (fgets(line, sizeof(line), file)) {
        char *s = line;
        if (*s == '#' || *s == ';' || *s == '\n' || *s == '\r') continue;
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = '\0';
        char *key = trim(s);
        char *value = trim(eq + 1);
        if (*key) {
            nv_config_set(config, key, value);
        }
    }
    fclose(file);
    return true;
}

bool nv_config_load_env(nv_config *config, const char *prefix) {
    if (!prefix) return false;
    extern char **environ;
    size_t prefix_len = strlen(prefix);
    char **env;
    for (env = environ; *env; env++) {
        if (strncmp(*env, prefix, prefix_len) == 0 && (*env)[prefix_len] == '_') {
            char *entry = *env;
            char *key = entry + prefix_len + 1;
            char *eq = strchr(key, '=');
            if (eq) {
                *eq = '\0';
                char lowered[128];
                size_t i;
                size_t key_len = strlen(key);
                if (key_len >= sizeof(lowered)) key_len = sizeof(lowered) - 1;
                for (i = 0; i < key_len; i++) {
                    char c = key[i];
                    if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
                    if (c == '_') c = '-';
                    lowered[i] = c;
                }
                lowered[key_len] = '\0';
                nv_config_set(config, lowered, eq + 1);
            }
        }
    }
    return true;
}
