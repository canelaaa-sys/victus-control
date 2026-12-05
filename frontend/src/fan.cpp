#include "fan.hpp"
#include <iostream>

VictusFanControl::VictusFanControl(std::shared_ptr<VictusSocketClient> client) : socket_client(client)
{
	fan_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
	gtk_widget_set_margin_top(fan_page, 20);
	gtk_widget_set_margin_bottom(fan_page, 20);
	gtk_widget_set_margin_start(fan_page, 20);
	gtk_widget_set_margin_end(fan_page, 20);

	setup_fan_section();
	setup_advanced_section();

	update_fan_speeds();
	update_fan_mode_from_device();

	// Refresh every 2 s so the page follows changes made by the EC or other tools.
	g_timeout_add_seconds(2, [](gpointer data) -> gboolean {
		auto self = static_cast<VictusFanControl *>(data);
		self->update_fan_speeds();
		self->update_fan_mode_from_device();
		return G_SOURCE_CONTINUE;
	}, this);
}

VictusFanControl::~VictusFanControl()
{
	if (keep_max_timer_id)
		g_source_remove(keep_max_timer_id);
}

GtkWidget *VictusFanControl::get_page()
{
	return fan_page;
}

GtkWidget *VictusFanControl::add_section_title(const char *text)
{
	GtkWidget *title = gtk_label_new(nullptr);
	char *markup = g_markup_printf_escaped("<b>%s</b>", text);
	gtk_label_set_markup(GTK_LABEL(title), markup);
	g_free(markup);
	gtk_widget_set_halign(title, GTK_ALIGN_START);
	gtk_box_append(GTK_BOX(fan_page), title);
	return title;
}

// ===================================================================== Fans

void VictusFanControl::setup_fan_section()
{
	add_section_title("Fans");

	fan1_speed_label = gtk_label_new("Fan 1: N/A RPM");
	gtk_widget_set_halign(fan1_speed_label, GTK_ALIGN_START);
	gtk_box_append(GTK_BOX(fan_page), fan1_speed_label);

	fan2_speed_label = gtk_label_new("Fan 2: N/A RPM");
	gtk_widget_set_halign(fan2_speed_label, GTK_ALIGN_START);
	gtk_box_append(GTK_BOX(fan_page), fan2_speed_label);

	// Auto | Max: a linked pair of toggle buttons, applied as soon as you click.
	GtkWidget *mode_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
	gtk_widget_add_css_class(mode_box, "linked");
	gtk_widget_set_halign(mode_box, GTK_ALIGN_START);

	auto_button = gtk_toggle_button_new_with_label("Auto");
	max_button = gtk_toggle_button_new_with_label("Max");
	gtk_toggle_button_set_group(GTK_TOGGLE_BUTTON(max_button), GTK_TOGGLE_BUTTON(auto_button));
	gtk_widget_set_tooltip_text(auto_button,
		"Auto: the laptop speeds the fans up and down with temperature.\n"
		"Quietest option and the right choice almost always.");
	gtk_widget_set_tooltip_text(max_button,
		"Max: both fans at full speed. Coolest temperatures, but loud.\n"
		"Useful for long gaming sessions or heavy work.");
	gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(auto_button), TRUE);

	gtk_box_append(GTK_BOX(mode_box), auto_button);
	gtk_box_append(GTK_BOX(mode_box), max_button);
	gtk_box_append(GTK_BOX(fan_page), mode_box);

	GtkWidget *hint = gtk_label_new("Auto lets the laptop control the fans. Max runs them at full speed.");
	gtk_widget_set_halign(hint, GTK_ALIGN_START);
	gtk_widget_add_css_class(hint, "dim-label");
	gtk_box_append(GTK_BOX(fan_page), hint);

	g_signal_connect(auto_button, "toggled", G_CALLBACK(on_fan_mode_toggled), this);
	g_signal_connect(max_button, "toggled", G_CALLBACK(on_fan_mode_toggled), this);
}

void VictusFanControl::update_fan_speeds()
{
	std::string fan1 = socket_client->send_command_async(GET_FAN_SPEED).get();
	std::string fan2 = socket_client->send_command_async(GET_FAN_SPEED2).get();

	gtk_label_set_text(GTK_LABEL(fan1_speed_label), ("Fan 1: " + fan1 + " RPM").c_str());
	gtk_label_set_text(GTK_LABEL(fan2_speed_label), ("Fan 2: " + fan2 + " RPM").c_str());
}

void VictusFanControl::show_fan_mode(bool max)
{
	updating_ui = true;
	gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(max ? max_button : auto_button), TRUE);
	updating_ui = false;
}

void VictusFanControl::update_fan_mode_from_device()
{
	std::string mode = socket_client->send_command_async(GET_FAN).get();
	if (mode == "AUTO" || mode == "MAX")
		show_fan_mode(mode == "MAX");
	else
		std::cerr << "Error while getting fan mode: " << mode << std::endl;
}

// Sends AUTO or MAX to the backend. Choosing AUTO also turns "Keep MAX on" off.
bool VictusFanControl::set_fan_mode(bool max)
{
	if (!max)
		stop_keep_max();

	std::string reply = socket_client->send_command_async(SET_FAN, max ? "MAX" : "AUTO").get();
	if (reply != "OK")
	{
		std::cerr << "Failed to set fan mode: " << reply << std::endl;
		update_fan_mode_from_device();
		return false;
	}

	show_fan_mode(max);
	return true;
}

void VictusFanControl::on_fan_mode_toggled(GtkToggleButton *button, gpointer data)
{
	auto self = static_cast<VictusFanControl *>(data);

	// Each click toggles two buttons; only act on the one that became active.
	if (self->updating_ui || !gtk_toggle_button_get_active(button))
		return;

	self->set_fan_mode(GTK_WIDGET(button) == self->max_button);
}

// ===================================================================== Advanced

void VictusFanControl::setup_advanced_section()
{
	GtkWidget *expander = gtk_expander_new("Advanced");
	gtk_widget_set_margin_top(expander, 10);
	gtk_box_append(GTK_BOX(fan_page), expander);

	GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
	gtk_widget_set_margin_top(box, 6);
	gtk_expander_set_child(GTK_EXPANDER(expander), box);

	GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
	GtkWidget *label = gtk_label_new("Keep MAX on");
	keep_max_switch = gtk_switch_new();
	gtk_widget_set_tooltip_text(row,
		"Re-applies Max every 60 seconds, for laptops whose firmware switches\n"
		"Max back to Auto by itself. Turning it off returns the fans to Auto.");
	gtk_widget_set_valign(keep_max_switch, GTK_ALIGN_CENTER);
	gtk_box_append(GTK_BOX(row), label);
	gtk_box_append(GTK_BOX(row), keep_max_switch);
	gtk_box_append(GTK_BOX(box), row);

	GtkWidget *hint = gtk_label_new(
		"Only needed if Max switches back to Auto by itself after about 2 minutes\n"
		"(some Victus models do this). While on, Max is re-applied every 60 seconds.");
	gtk_widget_set_halign(hint, GTK_ALIGN_START);
	gtk_widget_add_css_class(hint, "dim-label");
	gtk_box_append(GTK_BOX(box), hint);

	g_signal_connect(keep_max_switch, "state-set", G_CALLBACK(on_keep_max_changed), this);
}

void VictusFanControl::stop_keep_max()
{
	if (keep_max_timer_id)
	{
		g_source_remove(keep_max_timer_id);
		keep_max_timer_id = 0;
	}

	if (keep_max_switch && gtk_switch_get_active(GTK_SWITCH(keep_max_switch)))
	{
		updating_ui = true;
		gtk_switch_set_active(GTK_SWITCH(keep_max_switch), FALSE);
		updating_ui = false;
	}
}

gboolean VictusFanControl::on_keep_max_changed(GtkSwitch *, gboolean state, gpointer data)
{
	auto self = static_cast<VictusFanControl *>(data);
	if (self->updating_ui)
		return FALSE;  // let GTK update the switch normally

	if (state)
	{
		if (!self->set_fan_mode(true))
			return TRUE;  // couldn't set MAX: leave the switch off

		self->keep_max_timer_id = g_timeout_add_seconds(60, [](gpointer d) -> gboolean {
			auto s = static_cast<VictusFanControl *>(d);
			s->socket_client->send_command_async(SET_FAN, "MAX").get();  // resets the EC's timer
			return G_SOURCE_CONTINUE;
		}, self);
	}
	else
	{
		// Turning it off returns the fans to Auto (same as the old "Stop PERMA MAX" button).
		self->set_fan_mode(false);
	}

	return FALSE;
}
