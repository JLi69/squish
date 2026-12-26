#include "settings.hpp"
#include "importfile.hpp"
#include <fstream>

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
	std::vector<impfile::Entry> entries = impfile::parseFile(path);
	if(entries.empty()) {
		fprintf(stderr, "Failed to load settings at %s, using defaults.\n", path);
		return;
	}

	setVolume(atof(entries.at(0).getVar("volume").c_str()));
	setFullscreen(entries.at(0).getVar("fullscreen") == "true");
}

void GlobalSettings::saveToFile(const char *const path) {
	impfile::Entry entry;
	entry.name = "settings";
	impfile::addFloat(entry, "volume", volume);
	impfile::addBoolean(entry, "fullscreen", fullscreen);

	std::ofstream file(path);
	if(!file.is_open()) {
		fprintf(stderr, "Failed to save settings to %s.\n", path);
		return;
	}
	file << impfile::entryToString(entry) << '\n';
	file.close();
}
