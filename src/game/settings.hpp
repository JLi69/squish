#pragma once

const char SETTINGS_PATH[] = "settings.impfile";

class GlobalSettings {
	float volume = 1.0f;
	bool fullscreen = false;
	GlobalSettings();
public:
	static GlobalSettings* get();

	void loadFromFile(const char *const path);
	void saveToFile(const char *const path);

	void setFullscreen(bool enable);
	// gets clamped between 0.0 and 1.0
	void setVolume(float value);
	
	bool getFullscreen() const;
	float getVolume() const;

	void restoreDefaults() const;
};

#define SETTINGS GlobalSettings::get()
