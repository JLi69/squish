#include "settings.hpp"

GlobalSettings::GlobalSettings() {
	// Do nothing
}

GlobalSettings* GlobalSettings::get() {
	static GlobalSettings *settings = new GlobalSettings;
	return settings;
}

void GlobalSettings::setFullscreen(bool enable) {
	fullscreen = enable;
}

void GlobalSettings::setVolume(float value) {
	if(value < 0.0f)
		volume = 0.0f;
	else if(value > 1.0f)
		volume = 1.0f;
	else
		volume = value;
}

bool GlobalSettings::getFullscreen() const {
	return fullscreen;
}

float GlobalSettings::getVolume() const {
	return volume;
}

void GlobalSettings::restoreDefaults() const {
	*get() = GlobalSettings();
}

void GlobalSettings::loadFromFile(const char *const path) {
	
}

void GlobalSettings::saveToFile(const char *const path) {

}
