#pragma once
enum class RuntimeFeatureSettingType { NLFXRouting };
enum RuntimeFeatureStateToggle { Off, On };
struct RoutingTestSettings {
	bool enabled{true};
	bool isOn(RuntimeFeatureSettingType) const { return enabled; }
	void set(RuntimeFeatureSettingType, RuntimeFeatureStateToggle value) { enabled = value == On; }
};
inline RoutingTestSettings runtimeFeatureSettings;
