#ifndef __SETTINGS__
#define __SETTINGS__

#define SETTING_LENGTH 32

typedef struct {
  const char *key;
  char *var;
  const char *name;
  bool required;
} Settings;

extern void init_settings();
extern int NumSettings;
extern Settings AppSettings[];

#endif
