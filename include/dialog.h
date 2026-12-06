#pragma once

// Dialog types
#define DIALOG_TYPE_OK		0
#define DIALOG_TYPE_YESNO	1

// Notif icons
#define NOTIF_ICON   "cxml://psnotification/tex_default_icon_notification"

int show_dialog(int dialog_type, const char * format, ...);
int osk_dialog_get_text(const char* title, char* text, uint32_t size, uint32_t userId);
void init_progress_bar(const char* msg);
void update_progress_bar(uint64_t progress, const uint64_t total_size, const char* msg);
void end_progress_bar(void);
void init_loading_screen(const char* msg);
void stop_loading_screen(void);
void notify_popup(const char *p_Uri, const char *p_Format, ...);
#define show_message(...)	show_dialog(DIALOG_TYPE_OK, __VA_ARGS__)