#ifndef FAN_HPP
#define FAN_HPP

#include <gtk/gtk.h>
#include <string>
#include "socket.hpp"

class VictusFanControl
{
public:
	GtkWidget *fan_page;

	VictusFanControl(std::shared_ptr<VictusSocketClient> client);
	~VictusFanControl();

	GtkWidget *get_page();

private:
	std::shared_ptr<VictusSocketClient> socket_client;

	// --- Fans -----------------------------------------------------------
	GtkWidget *fan1_speed_label {};
	GtkWidget *fan2_speed_label {};
	GtkWidget *auto_button {};             // "Auto" / "Max" are a linked toggle pair
	GtkWidget *max_button {};

	// --- Advanced: keep MAX on -----------------------------------------
	// Some Victus firmware (e.g. 16-s0xxx/s1xxx) drops MAX back to AUTO after ~120 s.
	// "Keep MAX on" re-sends MAX every 60 s to work around that.
	GtkWidget *keep_max_switch {};
	guint keep_max_timer_id { 0 };

	// True while the UI is being changed from code, so signal handlers don't send commands back.
	bool updating_ui { false };

	GtkWidget *add_section_title(const char *text);
	void setup_fan_section();
	void setup_advanced_section();

	void update_fan_speeds();
	void update_fan_mode_from_device();
	void show_fan_mode(bool max);

	bool set_fan_mode(bool max);
	void stop_keep_max();

	static void on_fan_mode_toggled(GtkToggleButton *button, gpointer data);
	static gboolean on_keep_max_changed(GtkSwitch *sw, gboolean state, gpointer data);
};

#endif // FAN_HPP
