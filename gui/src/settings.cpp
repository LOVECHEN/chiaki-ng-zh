// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL

#include <settings.h>
#include <SDL.h>
#include <QFile>
#include <QFileInfo>
#include <QUrl>
#include <QKeySequence>
#include <QCoreApplication>

#include <chiaki/config.h>

#define SETTINGS_VERSION 2

// ---- 读写辅助：键名与默认值都由调用处给出，存储格式与原先逐个手写的版本一致 ----
template<class T> static T rd(const QSettings &s, const QString &k, const T &d)
{
	return s.value(k, QVariant::fromValue(d)).template value<T>();
}

// 枚举以字符串存储：读不到或不认识的值都回落到默认值
template<class E> static E rdEnum(const QSettings &s, const QString &k, const QMap<E, QString> &m, E d)
{
	return m.key(s.value(k, m[d]).toString(), d);
}

// QString::number(v, 'f', p) 与原来的 QString("%1").arg(v, 0, 'f', p) 输出完全相同
static void wrFloat(QSettings &s, const QString &k, float v, int prec)
{
	s.setValue(k, QString::number(v, 'f', prec));
}

// placebo 的布尔项以 "yes"/"no" 存储；lower 为 true 时大小写不敏感（沿用各项原先的行为）
static bool rdYesNo(const QSettings &s, const QString &k, bool def_yes, bool lower)
{
	QString value = s.value(k, def_yes ? "yes" : "no").toString();
	if(lower)
		value = value.toLower();
	return value == "yes";
}

static void wrYesNo(QSettings &s, const QString &k, bool yes)
{
	s.setValue(k, yes ? "yes" : "no");
}
static const int PORT_GUESS_COUNT_DEFAULT = 75;
static const int PORT_GUESS_SOCKS_DEFAULT = 250;

static const QMap<PlaceboFrameMixer, QString> placebo_frame_mixer_values = {
	{ PlaceboFrameMixer::None, "none" },
	{ PlaceboFrameMixer::Oversample, "oversample" },
	{ PlaceboFrameMixer::Hermite, "hermite" },
	{ PlaceboFrameMixer::Linear, "linear" },
	{ PlaceboFrameMixer::Cubic, "cubic" },
};

static const PlaceboFrameMixer placebo_frame_mixer_default = PlaceboFrameMixer::None;

static const QMap<PlaceboDeinterlacePreset, QString> placebo_deinterlace_preset_values = {
	{ PlaceboDeinterlacePreset::Default, "default" },
};

static const PlaceboDeinterlacePreset placebo_deinterlace_preset_default = PlaceboDeinterlacePreset::Default;

static const QMap<PlaceboDeinterlaceAlgorithm, QString> placebo_deinterlace_algo_values = {
	{ PlaceboDeinterlaceAlgorithm::Weave, "weave" },
	{ PlaceboDeinterlaceAlgorithm::Bob, "bob" },
	{ PlaceboDeinterlaceAlgorithm::Yadif, "yadif" },
	{ PlaceboDeinterlaceAlgorithm::Bwdif, "bwdif" },
};

static const PlaceboDeinterlaceAlgorithm placebo_deinterlace_algo_default = PlaceboDeinterlaceAlgorithm::Yadif;

static const QString frame_mixer_key = QStringLiteral("settings/placebo_frame_mixer");

static void MigrateSettingsTo2(QSettings *settings)
{
	QList<QMap<QString, QVariant>> hosts;
	int count = settings->beginReadArray("registered_hosts");
	for(int i=0; i<count; i++)
	{
		settings->setArrayIndex(i);
		QMap<QString, QVariant> host;
		for(QString k : settings->allKeys())
			host[k] = settings->value(k);
		hosts.append(host);
	}
	settings->endArray();
	settings->remove("registered_hosts");
	settings->beginWriteArray("registered_hosts");
	int i=0;
	for(const auto &host : hosts)
	{
		settings->setArrayIndex(i);
		settings->setValue("target", (int)CHIAKI_TARGET_PS4_10);
		for(auto it = host.constBegin(); it != host.constEnd(); it++)
		{
			QString k = it.key();
			if(k == "ps4_nickname")
				k = "server_nickname";
			else if(k == "ps4_mac")
				k = "server_mac";
			settings->setValue(k, it.value());
		}
		i++;
	}
	settings->endArray();

	QString hw_decoder = settings->value("settings/hw_decode_engine").toString();
	settings->remove("settings/hw_decode_engine");
	if(hw_decoder != "none")
		settings->setValue("settings/hw_decoder", hw_decoder);
}

static void MigrateSettings(QSettings *settings)
{
	int version_prev = settings->value("version", 0).toInt();
	if(version_prev < 1)
		return;
	if(version_prev > SETTINGS_VERSION)
	{
		CHIAKI_LOGE(NULL, "Settings version %d is higher than application one (%d)", version_prev, SETTINGS_VERSION);
		return;
	}
	while(version_prev < SETTINGS_VERSION)
	{
		version_prev++;
		switch(version_prev)
		{
			case 2:
				CHIAKI_LOGI(NULL, "Migrating settings to 2");
				MigrateSettingsTo2(settings);
				break;
			default:
				break;
		}
	}
}

static const QMap<PlaceboUpscaler, QString> placebo_upscaler_values = {
	{ PlaceboUpscaler::None, "none" },
	{ PlaceboUpscaler::Nearest, "nearest" },
	{ PlaceboUpscaler::Bilinear, "bilinear" },
	{ PlaceboUpscaler::Oversample, "oversample" },
	{ PlaceboUpscaler::Bicubic, "bicubic" },
	{ PlaceboUpscaler::Gaussian, "gaussian" },
	{ PlaceboUpscaler::CatmullRom, "catmull_rom" },
	{ PlaceboUpscaler::Lanczos, "lanczos" },
	{ PlaceboUpscaler::EwaLanczos, "ewa_lanczos" },
	{ PlaceboUpscaler::EwaLanczosSharp, "ewa_lanczossharp" },
	{ PlaceboUpscaler::EwaLanczos4Sharpest, "ewa_lanczos4sharpest" },
	{ PlaceboUpscaler::FSR, "fsr" },
	{ PlaceboUpscaler::FSRCNNX8, "fsrcnnx_x2_8_0_4_1" },
	{ PlaceboUpscaler::FSRCNNX16, "fsrcnnx_x2_16_0_4_1" },
};

// B29：getter 的默认值与首次初始化写入的值统一为同一组常量
static const PlaceboUpscaler placebo_upscaler_default = PlaceboUpscaler::EwaLanczos;
// 用 double 写入，与原先 setValue(..., 0.3) 存出的文本一致
static const double placebo_contrast_recovery_default = 0.3;
static const double placebo_peak_percentile_default = 99.995;

static void InitializePlaceboSettings(QSettings *settings)
{
	if(settings->contains("placebo_settings/version"))
		return;
	settings->beginGroup("placebo_settings");
	settings->setValue("version", "0");
	settings->setValue("upscaler", placebo_upscaler_values[placebo_upscaler_default]);
	settings->setValue("deinterlace", "no");
	settings->setValue("deinterlace_preset", "default");
	settings->setValue("deinterlace_algo", "yadif");
	settings->setValue("deinterlace_skip_spatial", "no");
	settings->setValue("deband", "yes");
	settings->setValue("peak_detect_preset", "high_quality");
	settings->setValue("color_map_preset", "high_quality");
	settings->setValue("contrast_recovery", placebo_contrast_recovery_default);
	settings->setValue("peak_percentile", placebo_peak_percentile_default);
	settings->endGroup();
}

static void MigrateLegacyFrameMixerSetting(QSettings *settings, QSettings *placebo_settings,
                                           const QStringList *profiles = nullptr, bool allowOverwrite = false)
{
	if (!settings || !placebo_settings)
		return;
	if (settings->contains(frame_mixer_key) && !allowOverwrite)
		return;

	placebo_settings->beginGroup("placebo_settings");
	if (!placebo_settings->contains("frame_mixer")) {
		placebo_settings->endGroup();
		return;
	}
	const QString legacy = placebo_settings->value("frame_mixer").toString().trimmed().toLower();
	if (legacy.isEmpty()) {
		placebo_settings->endGroup();
		return;
	}
	// 值表是一一对应的，认识的旧值原样迁移
	if (!placebo_frame_mixer_values.values().contains(legacy)) {
		placebo_settings->endGroup();
		return;
	}
	const QString mapped = legacy;

	auto apply_frame_mixer = [&](QSettings &target) {
		if (!allowOverwrite && target.contains(frame_mixer_key))
			return;
		target.setValue(frame_mixer_key, mapped);
	};

	apply_frame_mixer(*settings);
	if (profiles) {
		for (const QString &profile : *profiles) {
			QSettings profile_settings(QCoreApplication::organizationName(),
			                           QStringLiteral("%1-%2").arg(QCoreApplication::applicationName(), profile));
			apply_frame_mixer(profile_settings);
		}
	}

	placebo_settings->remove("frame_mixer");
	placebo_settings->endGroup();
}

static void MigrateVideoProfile(QSettings *settings)
{
	if(settings->contains("settings/resolution"))
	{
		settings->setValue("settings/resolution_local_ps5", settings->value("settings/resolution"));
		settings->remove("settings/resolution");
	}
	if(settings->contains("settings/fps"))
	{
		settings->setValue("settings/fps_local_ps5", settings->value("settings/fps"));
		settings->remove("settings/fps");
	}
	if(settings->contains("settings/codec"))
	{
		settings->setValue("settings/codec_local_ps5", settings->value("settings/codec"));
		settings->remove("settings/codec");
	}
	if(settings->contains("settings/bitrate"))
	{
		settings->setValue("settings/bitrate_local_ps5", settings->value("settings/bitrate"));
		settings->remove("settings/bitrate");
	}
}

static void MigrateControllerMappings(QSettings *settings)
{
	QList<QMap<QString, QString>> mappings;
	int count = settings->beginReadArray("controller_mappings");
	for(int i=0; i<count; i++)
	{
		settings->setArrayIndex(i);
		QMap<QString, QString> mapping;
		for(QString k : settings->allKeys())
			mapping.insert(k, settings->value(k).toString());
		mappings.append(mapping);
	}
	settings->endArray();

	// 只有存在旧的 guid 字段或十进制 vid:pid 时才需要回写（避免每次启动都重写整个数组）
	bool needs_migration = false;
	for(const auto &mapping : mappings)
	{
		if(mapping.contains("guid"))
			needs_migration = true;
		const QString vidpid = mapping.value("vidpid");
		if(vidpid.contains(":") && !vidpid.contains("x"))
			needs_migration = true;
	}
	if(!needs_migration)
		return;

	settings->beginWriteArray("controller_mappings");
	int i=0;
	for(const auto &mapping : mappings)
	{
		settings->setArrayIndex(i);
		for(auto it = mapping.constBegin(); it != mapping.constEnd(); it++)
		{
			QString k = it.key();
			// change old guid field to new vidpid
			if(k == "guid")
			{
				k = "vidpid";
				settings->remove("guid");
				if(settings->value("vidpid").toString().isEmpty())
					settings->setValue(k, it.value());
			}
			if(k == "vidpid")
			{
				// move decimal vid/pid to hexadecimal vid/pid
				if(it.value().contains(":") && !it.value().contains("x"))
				{
					QStringList ids = it.value().split(u':');
					if(ids.length() == 2)
					{
						auto vid = ids.at(0).toUInt();
						auto pid = ids.at(1).toUInt();
						QString vid_pid = QString("0x%1:0x%2").arg(vid, 4, 16, QChar('0')).arg(pid, 4, 16, QChar('0'));
						settings->setValue(k, vid_pid);
					}
				}
			}
		}
		i++;
	}
	settings->endArray();
}

Settings::Settings(const QString &conf, QObject *parent) : QObject(parent),
	time_format("yyyy-MM-dd HH:mm:ss t"),
	settings(QCoreApplication::organizationName(), conf.isEmpty() ? QCoreApplication::applicationName() : QStringLiteral("%1-%2").arg(QCoreApplication::applicationName(), conf)),
	default_settings(QCoreApplication::organizationName(), QCoreApplication::applicationName()),
	placebo_settings(QCoreApplication::organizationName(), QStringLiteral("pl_render_params"))
{
	settings.setFallbacksEnabled(false);
	MigrateSettings(&settings);
	MigrateVideoProfile(&settings);
	MigrateControllerMappings(&settings);
	manual_hosts_id_next = 0;
	settings.setValue("version", SETTINGS_VERSION);
	LoadRegisteredHosts();
	LoadHiddenHosts();
	LoadManualHosts();
	LoadControllerMappings();
	default_settings.setFallbacksEnabled(false);
	MigrateSettings(&default_settings);
	MigrateVideoProfile(&default_settings);
	default_settings.setValue("version", SETTINGS_VERSION);
	LoadProfiles();
	InitializePlaceboSettings(&placebo_settings);
	MigrateLegacyFrameMixerSetting(&settings, &placebo_settings, &profiles);
}

void Settings::ExportSettings(QString filepath)
{
	// append ini if not already added
	QFileInfo info(filepath);
	if(info.suffix().isEmpty())
		filepath += ".ini";
	QFile file(filepath);
	file.open(QIODevice::ReadWrite);
	file.close();
	QSettings settings_backup(filepath, QSettings::IniFormat);
	SaveRegisteredHosts(&settings_backup);
	SaveHiddenHosts(&settings_backup);
	SaveManualHosts(&settings_backup);
	SaveControllerMappings(&settings_backup);
    QStringList keys = settings.allKeys();
    for( QStringList::iterator i = keys.begin(); i != keys.end(); i++ )
    {
        settings_backup.setValue( *i, settings.value( *i ) );
    }
	// set hw decoder to auto since it's recommended and a platform specific decoder could cause a crash if imported on another platform
	settings_backup.setValue("settings/hw_decoder", "auto");
	settings_backup.setValue("settings/this_profile", GetCurrentProfile());
}


void Settings::ExportPlaceboSettings(QString filepath)
{
	// append ini if not already added
	QFileInfo info(filepath);
	if(info.suffix().isEmpty())
		filepath += ".ini";
	// create file if it doesn't exist
	QFile file(filepath);
	file.open(QIODevice::ReadWrite);
	file.close();
	QSettings settings_backup(filepath, QSettings::IniFormat);
    QStringList keys = placebo_settings.allKeys();
    for( QStringList::iterator i = keys.begin(); i != keys.end(); i++ )
    {
        settings_backup.setValue( *i, placebo_settings.value( *i ) );
    }
}

QMap<QString, QString> Settings::GetPlaceboValues()
{
	placebo_settings.beginGroup("placebo_settings");
	QStringList keys = placebo_settings.allKeys();
	keys.removeOne("version");
	QMap<QString, QString> placeboMap;
	foreach (const QString &key, keys)
	{
		placeboMap.insert(key, placebo_settings.value(key).toString());
	}
	placebo_settings.endGroup();
	return placeboMap;
}

void Settings::ImportSettings(QString filepath)
{
	QSettings settings_backup(filepath, QSettings::IniFormat);
	LoadRegisteredHosts(&settings_backup);
	LoadHiddenHosts(&settings_backup);
	LoadManualHosts(&settings_backup);
	LoadControllerMappings(&settings_backup);
	QString profile = settings_backup.value("settings/this_profile").toString();
	if(profile.isEmpty())
	{
		settings.clear();
		SaveRegisteredHosts();
		SaveHiddenHosts();
		SaveManualHosts();
		SaveControllerMappings();
		QStringList keys = settings_backup.allKeys();
		for( QStringList::iterator i = keys.begin(); i != keys.end(); i++ )
		{
			settings.setValue( *i, settings_backup.value( *i ) );
		}
		MigrateLegacyFrameMixerSetting(&settings, &placebo_settings, nullptr, true);
		SetCurrentProfile(std::move(profile));
	}
	else
	{
		QSettings profile_settings(QCoreApplication::organizationName(), QStringLiteral("%1-%2").arg(QCoreApplication::applicationName(), profile));
		profile_settings.clear();
		SaveRegisteredHosts(&profile_settings);
		SaveHiddenHosts(&profile_settings);
		SaveManualHosts(&profile_settings);
		SaveControllerMappings(&profile_settings);
		QStringList keys = settings_backup.allKeys();
		for( QStringList::iterator i = keys.begin(); i != keys.end(); i++ )
		{
			profile_settings.setValue( *i, settings_backup.value( *i ) );
		}
		MigrateLegacyFrameMixerSetting(&profile_settings, &placebo_settings, nullptr, true);
		SetCurrentProfile(std::move(profile));
	}
}

void Settings::ImportPlaceboSettings(QString filepath)
{
	QSettings settings_backup(filepath, QSettings::IniFormat);
	placebo_settings.clear();
	QStringList keys = settings_backup.allKeys();
	for( QStringList::iterator i = keys.begin(); i != keys.end(); i++ )
	{
		placebo_settings.setValue( *i, settings_backup.value( *i ) );
	}
	MigrateLegacyFrameMixerSetting(&settings, &placebo_settings, nullptr, true);
}

uint32_t Settings::GetLogLevelMask()
{
	uint32_t mask = CHIAKI_LOG_ALL;
	if(!GetLogVerbose())
		mask &= ~CHIAKI_LOG_VERBOSE;
	return mask;
}

QRect Settings::GetGeometry() const
{
	return settings.value("settings/geometry", QRect()).toRect();
}

void Settings::SetGeometry(QRect geometry)
{
	settings.setValue("settings/geometry", geometry);
}

QRect Settings::GetStreamGeometry() const
{
	return settings.value("settings/stream_geometry", QRect()).toRect();
}

void Settings::SetStreamGeometry(QRect geometry)
{
	settings.setValue("settings/stream_geometry", geometry);
}

static const QMap<RumbleHapticsIntensity, QString> intensities = {
	{ RumbleHapticsIntensity::Off, "Off" },
	{ RumbleHapticsIntensity::VeryWeak, "Very weak"},
	{ RumbleHapticsIntensity::Weak, "Weak" },
	{ RumbleHapticsIntensity::Normal, "Normal" },
	{ RumbleHapticsIntensity::Strong, "Strong" },
	{ RumbleHapticsIntensity::VeryStrong, "Very Strong" }
};

static const RumbleHapticsIntensity intensity_default = RumbleHapticsIntensity::Normal;

RumbleHapticsIntensity Settings::GetRumbleHapticsIntensity() const
{
	return rdEnum(settings, "settings/rumble_haptics_intensity", intensities, intensity_default);
}

void Settings::SetRumbleHapticsIntensity(RumbleHapticsIntensity intensity)
{
	settings.setValue("settings/rumble_haptics_intensity", intensities[intensity]);
}

static const QMap<ChiakiVideoResolutionPreset, QString> resolutions = {
	{ CHIAKI_VIDEO_RESOLUTION_PRESET_360p, "360p" },
	{ CHIAKI_VIDEO_RESOLUTION_PRESET_540p, "540p" },
	{ CHIAKI_VIDEO_RESOLUTION_PRESET_720p, "720p" },
	{ CHIAKI_VIDEO_RESOLUTION_PRESET_1080p, "1080p" }
};

static const ChiakiVideoResolutionPreset resolution_default_ps4 = CHIAKI_VIDEO_RESOLUTION_PRESET_720p;
static const ChiakiVideoResolutionPreset resolution_default_ps5_local = CHIAKI_VIDEO_RESOLUTION_PRESET_1080p;
static const ChiakiVideoResolutionPreset resolution_default_ps5_remote = CHIAKI_VIDEO_RESOLUTION_PRESET_720p;

static const QMap<ChiakiVideoFPSPreset, int> fps_values = {
	{ CHIAKI_VIDEO_FPS_PRESET_30, 30 },
	{ CHIAKI_VIDEO_FPS_PRESET_60, 60 }
};

static const ChiakiVideoFPSPreset fps_default = CHIAKI_VIDEO_FPS_PRESET_60;

// 本地/远程 × PS4/PS5 四组视频参数的键名和默认值
struct VideoSlot
{
	const char *resolution_key;
	const char *fps_key;
	const char *bitrate_key;
	ChiakiVideoResolutionPreset resolution_default;
};

enum VideoSlotIndex { VideoSlotLocalPS4, VideoSlotRemotePS4, VideoSlotLocalPS5, VideoSlotRemotePS5 };

static const VideoSlot video_slots[] = {
	{ "settings/resolution_local_ps4", "settings/fps_local_ps4", "settings/bitrate_local_ps4", resolution_default_ps4 },
	{ "settings/resolution_remote_ps4", "settings/fps_remote_ps4", "settings/bitrate_remote_ps4", resolution_default_ps4 },
	{ "settings/resolution_local_ps5", "settings/fps_local_ps5", "settings/bitrate_local_ps5", resolution_default_ps5_local },
	{ "settings/resolution_remote_ps5", "settings/fps_remote_ps5", "settings/bitrate_remote_ps5", resolution_default_ps5_remote },
};

static ChiakiVideoResolutionPreset rdResolution(const QSettings &s, VideoSlotIndex slot)
{
	return rdEnum(s, video_slots[slot].resolution_key, resolutions, video_slots[slot].resolution_default);
}

static void wrResolution(QSettings &s, VideoSlotIndex slot, ChiakiVideoResolutionPreset resolution)
{
	s.setValue(video_slots[slot].resolution_key, resolutions[resolution]);
}

static ChiakiVideoFPSPreset rdFPS(const QSettings &s, VideoSlotIndex slot)
{
	auto v = s.value(video_slots[slot].fps_key, fps_values[fps_default]).toInt();
	return fps_values.key(v, fps_default);
}

static void wrFPS(QSettings &s, VideoSlotIndex slot, ChiakiVideoFPSPreset fps)
{
	s.setValue(video_slots[slot].fps_key, fps_values[fps]);
}

static unsigned int rdBitrate(const QSettings &s, VideoSlotIndex slot)
{
	return s.value(video_slots[slot].bitrate_key, 0).toUInt();
}

static void wrBitrate(QSettings &s, VideoSlotIndex slot, unsigned int bitrate)
{
	s.setValue(video_slots[slot].bitrate_key, bitrate);
}

ChiakiVideoResolutionPreset Settings::GetResolutionLocalPS4() const		{ return rdResolution(settings, VideoSlotLocalPS4); }
ChiakiVideoResolutionPreset Settings::GetResolutionRemotePS4() const	{ return rdResolution(settings, VideoSlotRemotePS4); }
ChiakiVideoResolutionPreset Settings::GetResolutionLocalPS5() const		{ return rdResolution(settings, VideoSlotLocalPS5); }
ChiakiVideoResolutionPreset Settings::GetResolutionRemotePS5() const	{ return rdResolution(settings, VideoSlotRemotePS5); }
void Settings::SetResolutionLocalPS4(ChiakiVideoResolutionPreset resolution)	{ wrResolution(settings, VideoSlotLocalPS4, resolution); }
void Settings::SetResolutionRemotePS4(ChiakiVideoResolutionPreset resolution)	{ wrResolution(settings, VideoSlotRemotePS4, resolution); }
void Settings::SetResolutionLocalPS5(ChiakiVideoResolutionPreset resolution)	{ wrResolution(settings, VideoSlotLocalPS5, resolution); }
void Settings::SetResolutionRemotePS5(ChiakiVideoResolutionPreset resolution)	{ wrResolution(settings, VideoSlotRemotePS5, resolution); }

ChiakiVideoFPSPreset Settings::GetFPSLocalPS4() const	{ return rdFPS(settings, VideoSlotLocalPS4); }
ChiakiVideoFPSPreset Settings::GetFPSRemotePS4() const	{ return rdFPS(settings, VideoSlotRemotePS4); }
ChiakiVideoFPSPreset Settings::GetFPSLocalPS5() const	{ return rdFPS(settings, VideoSlotLocalPS5); }
ChiakiVideoFPSPreset Settings::GetFPSRemotePS5() const	{ return rdFPS(settings, VideoSlotRemotePS5); }
void Settings::SetFPSLocalPS4(ChiakiVideoFPSPreset fps)		{ wrFPS(settings, VideoSlotLocalPS4, fps); }
void Settings::SetFPSRemotePS4(ChiakiVideoFPSPreset fps)	{ wrFPS(settings, VideoSlotRemotePS4, fps); }
void Settings::SetFPSLocalPS5(ChiakiVideoFPSPreset fps)		{ wrFPS(settings, VideoSlotLocalPS5, fps); }
void Settings::SetFPSRemotePS5(ChiakiVideoFPSPreset fps)	{ wrFPS(settings, VideoSlotRemotePS5, fps); }

unsigned int Settings::GetBitrateLocalPS4() const	{ return rdBitrate(settings, VideoSlotLocalPS4); }
unsigned int Settings::GetBitrateRemotePS4() const	{ return rdBitrate(settings, VideoSlotRemotePS4); }
unsigned int Settings::GetBitrateLocalPS5() const	{ return rdBitrate(settings, VideoSlotLocalPS5); }
unsigned int Settings::GetBitrateRemotePS5() const	{ return rdBitrate(settings, VideoSlotRemotePS5); }
void Settings::SetBitrateLocalPS4(unsigned int bitrate)		{ wrBitrate(settings, VideoSlotLocalPS4, bitrate); }
void Settings::SetBitrateRemotePS4(unsigned int bitrate)	{ wrBitrate(settings, VideoSlotRemotePS4, bitrate); }
void Settings::SetBitrateLocalPS5(unsigned int bitrate)		{ wrBitrate(settings, VideoSlotLocalPS5, bitrate); }
void Settings::SetBitrateRemotePS5(unsigned int bitrate)	{ wrBitrate(settings, VideoSlotRemotePS5, bitrate); }

static const QMap<ChiakiCodec, QString> codecs = {
	{ CHIAKI_CODEC_H264, "h264" },
	{ CHIAKI_CODEC_H265, "h265" },
	{ CHIAKI_CODEC_H265_HDR, "h265_hdr" }
};

static const ChiakiCodec codec_default_ps5 = CHIAKI_CODEC_H265;
static const ChiakiCodec codec_default_ps4 = CHIAKI_CODEC_H264;

static ChiakiCodec clampCodecForBackend(RenderBackend backend, ChiakiCodec codec)
{
	if (backend == RenderBackend::OpenGL && codec == CHIAKI_CODEC_H265_HDR)
		return CHIAKI_CODEC_H265;
	return codec;
}

ChiakiCodec Settings::GetCodecPS4() const
{
	auto codec = rdEnum(settings, "settings/codec_ps4", codecs, codec_default_ps4);
	return codec;
}

ChiakiCodec Settings::GetCodecLocalPS5() const
{
	auto codec = rdEnum(settings, "settings/codec_local_ps5", codecs, codec_default_ps5);
	return clampCodecForBackend(GetRenderBackend(), codec);
}

ChiakiCodec Settings::GetCodecRemotePS5() const
{
	auto codec = rdEnum(settings, "settings/codec_remote_ps5", codecs, codec_default_ps5);
	return clampCodecForBackend(GetRenderBackend(), codec);
}

void Settings::SetCodecPS4(ChiakiCodec codec)
{
	settings.setValue("settings/codec_ps4", codecs[codec]);
}

void Settings::SetCodecLocalPS5(ChiakiCodec codec)
{
	settings.setValue("settings/codec_local_ps5", codecs[codec]);
}

void Settings::SetCodecRemotePS5(ChiakiCodec codec)
{
	settings.setValue("settings/codec_remote_ps5", codecs[codec]);
}

unsigned int Settings::GetAudioBufferSizeDefault() const
{
	return 9600;
}

unsigned int Settings::GetAudioBufferSizeRaw() const
{
	return rd<uint>(settings, "settings/audio_buffer_size", 0);
}

#if CHIAKI_LIB_ENABLE_PI_DECODER
static const QMap<Decoder, QString> decoder_values = {
	{ Decoder::Ffmpeg, "ffmpeg" },
	{ Decoder::Pi, "pi" }
};

static const Decoder decoder_default = Decoder::Pi;
#endif

Decoder Settings::GetDecoder() const
{
#if CHIAKI_LIB_ENABLE_PI_DECODER
	return rdEnum(settings, "settings/decoder", decoder_values, decoder_default);
#else
	return Decoder::Ffmpeg;
#endif
}

static const QMap<PlaceboPreset, QString> placebo_preset_values = {
	{ PlaceboPreset::Fast, "fast" },
	{ PlaceboPreset::Default, "default" },
	{ PlaceboPreset::HighQuality, "high_quality" },
	{ PlaceboPreset::HighQualitySpatial, "high_quality_spatial" },
	{ PlaceboPreset::HighQualityAdvancedSpatial, "high_quality_advanced_spatial" },
	{ PlaceboPreset::Custom, "custom" }
};

static const PlaceboPreset placebo_preset_default = PlaceboPreset::HighQuality;

PlaceboPreset Settings::GetPlaceboPreset() const
{
	return rdEnum(settings, "settings/placebo_preset", placebo_preset_values, placebo_preset_default);
}

void Settings::SetPlaceboPreset(PlaceboPreset preset)
{
	settings.setValue("settings/placebo_preset", placebo_preset_values[preset]);
}

static const QMap<RenderBackend, QString> render_backend_values = {
	{ RenderBackend::Vulkan, "vulkan" },
	{ RenderBackend::OpenGL, "opengl" },
};

static const RenderBackend render_backend_default = RenderBackend::Vulkan;

RenderBackend Settings::GetRenderBackend() const
{
	return rdEnum(settings, "settings/render_backend", render_backend_values, render_backend_default);
}

void Settings::SetRenderBackend(RenderBackend backend)
{
	if (GetRenderBackend() == backend)
		 return;

	settings.setValue("settings/render_backend",
			    render_backend_values.value(backend, render_backend_values[render_backend_default]));
}

void Settings::Sync()
{
	settings.sync();
	default_settings.sync();
	placebo_settings.sync();
}

float Settings::GetZoomFactor() const
{
	return rd<float>(settings, "settings/zoom_factor", -1);
}

void Settings::SetZoomFactor(float factor)
{
	wrFloat(settings, "settings/zoom_factor", factor, 2);
}

float Settings::GetPacketLossReportedMax() const
{
	if (settings.contains("settings/packet_loss_reported_max"))
		return settings.value("settings/packet_loss_reported_max").toFloat();
	if (settings.contains("settings/packet_loss_max"))
		return settings.value("settings/packet_loss_max").toFloat();
	return 0.05f;
}

void Settings::SetPacketLossReportedMax(float reported_max)
{
	wrFloat(settings, "settings/packet_loss_reported_max", reported_max, 2);
}

static const QMap<WindowType, QString> window_type_values = {
	{ WindowType::SelectedResolution, "Selected Resolution" },
	{ WindowType::CustomResolution, "Custom Resolution"},
	{ WindowType::AdjustableResolution, "Adjust Manually"},
	{ WindowType::Fullscreen, "Fullscreen" },
	{ WindowType::Zoom, "Zoom" },
	{ WindowType::Stretch, "Stretch" }
};

WindowType Settings::GetWindowType() const
{
	auto v = settings.value("settings/window_type", window_type_values[WindowType::Fullscreen]).toString();
	return window_type_values.key(v, WindowType::Fullscreen);
}

void Settings::SetWindowType(WindowType type)
{
	settings.setValue("settings/window_type", window_type_values[type]);
}

uint Settings::GetCustomResolutionWidth() const
{
	return rd<uint>(settings, "settings/custom_resolution_width", 1920);
}

void Settings::SetCustomResolutionWidth(uint width)
{
	settings.setValue("settings/custom_resolution_width", width);
}

uint Settings::GetCustomResolutionHeight() const
{
	return rd<uint>(settings, "settings/custom_resolution_length", 1080);
}

void Settings::SetCustomResolutionHeight(uint length)
{
	settings.setValue("settings/custom_resolution_length", length);
}

RegisteredHost Settings::GetAutoConnectHost() const
{
	const QByteArray mac = settings.value("settings/auto_connect_mac").toByteArray();
	return GetRegisteredHost(mac.size() == 6 ? HostMAC((const uint8_t *)mac.constData()) : HostMAC());
}

void Settings::SetAutoConnectHost(const QByteArray &mac)
{
	settings.setValue("settings/auto_connect_mac", mac);
}

QString Settings::GetHardwareDecoder() const
{
	return rd<QString>(settings, "settings/hw_decoder", "auto");
}

void Settings::SetHardwareDecoder(const QString &hw_decoder)
{
	settings.setValue("settings/hw_decoder", hw_decoder);
}

int Settings::GetAudioVolume() const
{
	return rd<int>(settings, "settings/audio_volume", SDL_MIX_MAXVOLUME);
}

void Settings::SetAudioVolume(int volume)
{
	settings.setValue("settings/audio_volume", volume);
}

unsigned int Settings::GetAudioBufferSize() const
{
	unsigned int v = GetAudioBufferSizeRaw();
	return v ? v : GetAudioBufferSizeDefault();
}

QString Settings::GetAudioOutDevice() const
{
	return settings.value("settings/audio_out_device").toString();
}

QString Settings::GetAudioInDevice() const
{
	return settings.value("settings/audio_in_device").toString();
}

void Settings::SetAudioOutDevice(QString device_name)
{
	settings.setValue("settings/audio_out_device", device_name);
}

void Settings::SetAudioInDevice(QString device_name)
{
	settings.setValue("settings/audio_in_device", device_name);
}

void Settings::SetAudioBufferSize(unsigned int size)
{
	settings.setValue("settings/audio_buffer_size", size);
}

unsigned int Settings::GetWifiDroppedNotif() const
{
	return rd<uint>(settings, "settings/wifi_dropped_notif_percent", 3);
}

void Settings::SetWifiDroppedNotif(unsigned int percent)
{
	settings.setValue("settings/wifi_dropped_notif_percent", percent);
}

bool Settings::GetPortGuessingEnabled() const
{
	return rd<bool>(settings, "settings/port_guessing_enabled", false);
}

void Settings::SetPortGuessingEnabled(bool enabled)
{
	settings.setValue("settings/port_guessing_enabled", enabled);
}

int Settings::GetPortGuessCount() const
{
	return rd<int>(settings, "settings/port_guessing_count", PORT_GUESS_COUNT_DEFAULT);
}

void Settings::SetPortGuessCount(int count)
{
	if(count < 0)
		count = 0;
	settings.setValue("settings/port_guessing_count", count);
}

int Settings::GetPortGuessSocketCount() const
{
	return rd<int>(settings, "settings/port_guessing_socket_count", PORT_GUESS_SOCKS_DEFAULT);
}

void Settings::SetPortGuessSocketCount(int count)
{
	if(count < 0)
		count = 0;
	settings.setValue("settings/port_guessing_socket_count", count);
}

#if CHIAKI_GUI_ENABLE_SPEEX

bool Settings::GetSpeechProcessingEnabled() const
{
	return rd<bool>(settings, "settings/enable_speech_processing", false);
}

int Settings::GetNoiseSuppressLevel() const
{
	return rd<int>(settings, "settings/noise_suppress_level", 6);
}

int Settings::GetEchoSuppressLevel() const
{
	return rd<int>(settings, "settings/echo_suppress_level", 30);
}

void Settings::SetSpeechProcessingEnabled(bool enabled)
{
	settings.setValue("settings/enable_speech_processing", enabled);
}

void Settings::SetNoiseSuppressLevel(int reduceby)
{
	settings.setValue("settings/noise_suppress_level", reduceby);
}

void Settings::SetEchoSuppressLevel(int reduceby)
{
	settings.setValue("settings/echo_suppress_level", reduceby);
}
#endif

QString Settings::GetPsnAuthToken() const
{
	return settings.value("settings/psn_auth_token").toString();
}

void Settings::SetPsnAuthToken(QString auth_token)
{
	settings.setValue("settings/psn_auth_token", auth_token);
}

QString Settings::GetPsnRefreshToken() const
{
	return settings.value("settings/psn_refresh_token").toString();
}

void Settings::SetPsnRefreshToken(QString refresh_token)
{
	settings.setValue("settings/psn_refresh_token", refresh_token);
}

QString Settings::GetPsnAuthTokenExpiry() const
{
	return settings.value("settings/psn_auth_token_expiry").toString();
}

void Settings::SetPsnAuthTokenExpiry(QString expiry_date)
{
	settings.setValue("settings/psn_auth_token_expiry", expiry_date);
}

QString Settings::GetCurrentProfile() const
{
	return default_settings.value("settings/current_profile").toString();
}

void Settings::SetCurrentProfile(QString profile)
{
	if(!profile.isEmpty() && !profiles.contains(profile))
	{
		profiles.append(profile);
		SaveProfiles();
		emit ProfilesUpdated();
	}
	default_settings.setValue("settings/current_profile", profile);
	emit CurrentProfileChanged();
}

bool Settings::GetKeyboardEnabled() const
{
	return rd<bool>(settings, "settings/keyboard_enabled", true);
}
void Settings::SetKeyboardEnabled(bool enabled)
{
	settings.setValue("settings/keyboard_enabled", enabled);
}

bool Settings::GetMouseTouchEnabled() const
{
	return rd<bool>(settings, "settings/mouse_touch_enabled", true);
}
void Settings::SetMouseTouchEnabled(bool enabled)
{
	settings.setValue("settings/mouse_touch_enabled", enabled);
}


bool Settings::GetDpadTouchEnabled() const
{
	return rd<bool>(settings, "settings/dpad_touch_enabled", true);
}

void Settings::SetDpadTouchEnabled(bool enabled)
{
	settings.setValue("settings/dpad_touch_enabled", enabled);
}

uint16_t Settings::GetDpadTouchIncrement() const
{
	return rd<uint>(settings, "settings/dpad_touch_increment", 30);
}

void Settings::SetDpadTouchIncrement(uint16_t increment)
{
	settings.setValue("settings/dpad_touch_increment", increment);
}

uint Settings::GetDpadTouchShortcut1() const {
	return rd<uint>(settings, "settings/dpad_touch_shortcut1", 9);
}
void Settings::SetDpadTouchShortcut1(uint button) {
	settings.setValue("settings/dpad_touch_shortcut1", button);
}

uint Settings::GetDpadTouchShortcut2() const {
	return rd<uint>(settings, "settings/dpad_touch_shortcut2", 10);
}
void Settings::SetDpadTouchShortcut2(uint button) {
	settings.setValue("settings/dpad_touch_shortcut2", button);
}

uint Settings::GetDpadTouchShortcut3() const {
	return rd<uint>(settings, "settings/dpad_touch_shortcut3", 7);
}
void Settings::SetDpadTouchShortcut3(uint button) {
	settings.setValue("settings/dpad_touch_shortcut3", button);
}

uint Settings::GetDpadTouchShortcut4() const {
	return rd<uint>(settings, "settings/dpad_touch_shortcut4", 0);
}
void Settings::SetDpadTouchShortcut4(uint button) {
	settings.setValue("settings/dpad_touch_shortcut4", button);
}

bool Settings::GetStreamMenuEnabled() const
{
	return rd<bool>(settings, "settings/stream_menu_enabled", true);
}

void Settings::SetStreamMenuEnabled(bool enabled)
{
	settings.setValue("settings/stream_menu_enabled", enabled);
}

uint Settings::GetStreamMenuShortcut1() const {
	return rd<uint>(settings, "settings/stream_menu_shortcut1", 9);
}
void Settings::SetStreamMenuShortcut1(uint button) {
	settings.setValue("settings/stream_menu_shortcut1", button);
}

uint Settings::GetStreamMenuShortcut2() const {
	return rd<uint>(settings, "settings/stream_menu_shortcut2", 10);
}
void Settings::SetStreamMenuShortcut2(uint button) {
	settings.setValue("settings/stream_menu_shortcut2", button);
}

uint Settings::GetStreamMenuShortcut3() const {
	return rd<uint>(settings, "settings/stream_menu_shortcut3", 11);
}
void Settings::SetStreamMenuShortcut3(uint button) {
	settings.setValue("settings/stream_menu_shortcut3", button);
}

uint Settings::GetStreamMenuShortcut4() const {
	return rd<uint>(settings, "settings/stream_menu_shortcut4", 12);
}
void Settings::SetStreamMenuShortcut4(uint button) {
	settings.setValue("settings/stream_menu_shortcut4", button);
}

QString Settings::GetPsnAccountId() const
{
	return settings.value("settings/psn_account_id").toString();
}

void Settings::SetPsnAccountId(QString account_id)
{
	settings.setValue("settings/psn_account_id", account_id);
}

static ChiakiConnectVideoProfile makeVideoProfile(ChiakiVideoResolutionPreset resolution, ChiakiVideoFPSPreset fps, unsigned int bitrate, ChiakiCodec codec)
{
	ChiakiConnectVideoProfile profile = {};
	chiaki_connect_video_profile_preset(&profile, resolution, fps);
	if(bitrate)
		profile.bitrate = bitrate;
	profile.codec = codec;
	return profile;
}

ChiakiConnectVideoProfile Settings::GetVideoProfileLocalPS4()
{
	return makeVideoProfile(GetResolutionLocalPS4(), GetFPSLocalPS4(), GetBitrateLocalPS4(), GetCodecPS4());
}

ChiakiConnectVideoProfile Settings::GetVideoProfileRemotePS4()
{
	return makeVideoProfile(GetResolutionRemotePS4(), GetFPSRemotePS4(), GetBitrateRemotePS4(), GetCodecPS4());
}

ChiakiConnectVideoProfile Settings::GetVideoProfileLocalPS5()
{
	return makeVideoProfile(GetResolutionLocalPS5(), GetFPSLocalPS5(), GetBitrateLocalPS5(), GetCodecLocalPS5());
}

ChiakiConnectVideoProfile Settings::GetVideoProfileRemotePS5()
{
	return makeVideoProfile(GetResolutionRemotePS5(), GetFPSRemotePS5(), GetBitrateRemotePS5(), GetCodecRemotePS5());
}

static const QMap<DisconnectAction, QString> disconnect_action_values = {
	{ DisconnectAction::Ask, "ask" },
	{ DisconnectAction::AlwaysNothing, "nothing" },
	{ DisconnectAction::AlwaysSleep, "sleep" }
};

static const DisconnectAction disconnect_action_default = DisconnectAction::Ask;

DisconnectAction Settings::GetDisconnectAction()
{
	return rdEnum(settings, "settings/disconnect_action", disconnect_action_values, disconnect_action_default);
}

void Settings::SetDisconnectAction(DisconnectAction action)
{
	settings.setValue("settings/disconnect_action", disconnect_action_values[action]);
}

static const QMap<SuspendAction, QString> suspend_action_values = {
	{ SuspendAction::Sleep, "sleep" },
	{ SuspendAction::Nothing, "nothing" },
};

static const SuspendAction suspend_action_default = SuspendAction::Nothing;

SuspendAction Settings::GetSuspendAction()
{
	return rdEnum(settings, "settings/suspend_action", suspend_action_values, suspend_action_default);
}

void Settings::SetSuspendAction(SuspendAction action)
{
	settings.setValue("settings/suspend_action", suspend_action_values[action]);
}

int Settings::GetDisplayTargetContrast() const
{
	return rd<int>(settings, "settings/display_target_contrast", 0);
}

void Settings::SetDisplayTargetContrast(int contrast)
{
	settings.setValue("settings/display_target_contrast", contrast);
}

int Settings::GetDisplayTargetPeak() const
{
	return rd<int>(settings, "settings/display_target_peak", 0);
}

void Settings::SetDisplayTargetPeak(int peak)
{
	settings.setValue("settings/display_target_peak", peak);
}

int Settings::GetDisplayTargetTrc() const
{
	return rd<int>(settings, "settings/display_target_trc", 0);
}

void Settings::SetDisplayTargetTrc(int trc)
{
	settings.setValue("settings/display_target_trc", trc);
}

int Settings::GetDisplayTargetPrim() const
{
	return rd<int>(settings, "settings/display_target_prim", 0);
}

void Settings::SetDisplayTargetPrim(int prim)
{
	settings.setValue("settings/display_target_prim", prim);
}




PlaceboUpscaler Settings::GetPlaceboUpscaler() const
{
	return rdEnum(placebo_settings, "placebo_settings/upscaler", placebo_upscaler_values, placebo_upscaler_default);
}

void Settings::SetPlaceboUpscaler(PlaceboUpscaler upscaler)
{
	placebo_settings.setValue("placebo_settings/upscaler", placebo_upscaler_values[upscaler]);
}

static const PlaceboUpscaler placebo_plane_upscaler_default = PlaceboUpscaler::None;

PlaceboUpscaler Settings::GetPlaceboPlaneUpscaler() const
{
	return rdEnum(placebo_settings, "placebo_settings/plane_upscaler", placebo_upscaler_values, placebo_plane_upscaler_default);
}

void Settings::SetPlaceboPlaneUpscaler(PlaceboUpscaler upscaler)
{
	placebo_settings.setValue("placebo_settings/plane_upscaler", placebo_upscaler_values[upscaler]);
}

static const QMap<PlaceboDownscaler, QString> placebo_downscaler_values = {
	{ PlaceboDownscaler::None, "none" },
	{ PlaceboDownscaler::Box, "box" },
	{ PlaceboDownscaler::Hermite, "hermite" },
	{ PlaceboDownscaler::Bilinear, "bilinear" },
	{ PlaceboDownscaler::Bicubic, "bicubic" },
	{ PlaceboDownscaler::Gaussian, "gaussian" },
	{ PlaceboDownscaler::CatmullRom, "catmull_rom" },
	{ PlaceboDownscaler::Mitchell, "mitchell" },
	{ PlaceboDownscaler::Lanczos, "lanczos" },
};

static const PlaceboDownscaler placebo_downscaler_default = PlaceboDownscaler::Hermite;

PlaceboDownscaler Settings::GetPlaceboDownscaler() const
{
	return rdEnum(placebo_settings, "placebo_settings/downscaler", placebo_downscaler_values, placebo_downscaler_default);
}

void Settings::SetPlaceboDownscaler(PlaceboDownscaler downscaler)
{
	placebo_settings.setValue("placebo_settings/downscaler", placebo_downscaler_values[downscaler]);
}

static const PlaceboDownscaler placebo_plane_downscaler_default = PlaceboDownscaler::None;

PlaceboDownscaler Settings::GetPlaceboPlaneDownscaler() const
{
	return rdEnum(placebo_settings, "placebo_settings/plane_downscaler", placebo_downscaler_values, placebo_plane_downscaler_default);
}

void Settings::SetPlaceboPlaneDownscaler(PlaceboDownscaler downscaler)
{
	placebo_settings.setValue("placebo_settings/plane_downscaler", placebo_downscaler_values[downscaler]);
}

PlaceboFrameMixer Settings::GetPlaceboFrameMixer() const
{
	auto v = settings.value(frame_mixer_key, placebo_frame_mixer_values[placebo_frame_mixer_default]).toString().toLower();
	return placebo_frame_mixer_values.key(v, placebo_frame_mixer_default);
}

void Settings::SetPlaceboFrameMixer(PlaceboFrameMixer frame_mixer)
{
	settings.setValue(frame_mixer_key, placebo_frame_mixer_values[frame_mixer]);
}

bool Settings::GetPlaceboDeinterlaceEnabled() const
{
	return rdYesNo(placebo_settings, "placebo_settings/deinterlace", false, true);
}

void Settings::SetPlaceboDeinterlaceEnabled(bool enabled)
{
	wrYesNo(placebo_settings, "placebo_settings/deinterlace", enabled);
}

PlaceboDeinterlacePreset Settings::GetPlaceboDeinterlacePreset() const
{
	return rdEnum(placebo_settings, "placebo_settings/deinterlace_preset", placebo_deinterlace_preset_values, placebo_deinterlace_preset_default);
}

void Settings::SetPlaceboDeinterlacePreset(PlaceboDeinterlacePreset preset)
{
	placebo_settings.setValue("placebo_settings/deinterlace_preset", placebo_deinterlace_preset_values[preset]);
}

PlaceboDeinterlaceAlgorithm Settings::GetPlaceboDeinterlaceAlgorithm() const
{
	return rdEnum(placebo_settings, "placebo_settings/deinterlace_algo", placebo_deinterlace_algo_values, placebo_deinterlace_algo_default);
}

void Settings::SetPlaceboDeinterlaceAlgorithm(PlaceboDeinterlaceAlgorithm algorithm)
{
	placebo_settings.setValue("placebo_settings/deinterlace_algo", placebo_deinterlace_algo_values[algorithm]);
}

bool Settings::GetPlaceboDeinterlaceSkipSpatial() const
{
	return rdYesNo(placebo_settings, "placebo_settings/deinterlace_skip_spatial", false, true);
}

void Settings::SetPlaceboDeinterlaceSkipSpatial(bool skip)
{
	wrYesNo(placebo_settings, "placebo_settings/deinterlace_skip_spatial", skip);
}

float Settings::GetPlaceboAntiringingStrength() const
{
	return rd<float>(placebo_settings, "placebo_settings/antiringing_strength", 0.0);
}

void Settings::SetPlaceboAntiringingStrength(float strength)
{
	wrFloat(placebo_settings, "placebo_settings/antiringing_strength", strength, 2);
}

bool Settings::GetPlaceboDebandEnabled() const
{
	return rdYesNo(placebo_settings, "placebo_settings/deband", true, false);
}

void Settings::SetPlaceboDebandEnabled(bool enabled)
{
	wrYesNo(placebo_settings, "placebo_settings/deband", enabled);
}

static const QMap<PlaceboDebandPreset, QString> placebo_deband_preset_values = {
	{ PlaceboDebandPreset::None, "" },
	{ PlaceboDebandPreset::Default, "default" },
};

static const PlaceboDebandPreset placebo_deband_preset_default = PlaceboDebandPreset::None;

PlaceboDebandPreset Settings::GetPlaceboDebandPreset() const
{
	return rdEnum(placebo_settings, "placebo_settings/deband_preset", placebo_deband_preset_values, placebo_deband_preset_default);
}

void Settings::SetPlaceboDebandPreset(PlaceboDebandPreset preset)
{
	if(placebo_deband_preset_values[preset].isEmpty())
		placebo_settings.remove("placebo_settings/deband_preset");
	else
		placebo_settings.setValue("placebo_settings/deband_preset", placebo_deband_preset_values[preset]);
}

int Settings::GetPlaceboDebandIterations() const
{
	return rd<int>(placebo_settings, "placebo_settings/deband_iterations", 1);
}

void Settings::SetPlaceboDebandIterations(int iterations)
{
	placebo_settings.setValue("placebo_settings/deband_iterations", iterations);
}

float Settings::GetPlaceboDebandThreshold() const
{
	return rd<float>(placebo_settings, "placebo_settings/deband_threshold", 3.0);
}

void Settings::SetPlaceboDebandThreshold(float threshold)
{
	placebo_settings.setValue("placebo_settings/deband_threshold",QString("%1").arg(threshold, 0, 'f', 1));
}

float Settings::GetPlaceboDebandRadius() const
{
	return rd<float>(placebo_settings, "placebo_settings/deband_radius", 16.0);
}

void Settings::SetPlaceboDebandRadius(float radius)
{
	wrFloat(placebo_settings, "placebo_settings/deband_radius", radius, 1);
}

float Settings::GetPlaceboDebandGrain() const
{
	return rd<float>(placebo_settings, "placebo_settings/deband_grain", 4.0);
}

void Settings::SetPlaceboDebandGrain(float grain)
{
	wrFloat(placebo_settings, "placebo_settings/deband_grain", grain, 1);
}

bool Settings::GetPlaceboSigmoidEnabled() const
{
	return rdYesNo(placebo_settings, "placebo_settings/sigmoid", true, false);
}

void Settings::SetPlaceboSigmoidEnabled(bool enabled)
{
	wrYesNo(placebo_settings, "placebo_settings/sigmoid", enabled);
}

static const QMap<PlaceboSigmoidPreset, QString> placebo_sigmoid_preset_values = {
	{ PlaceboSigmoidPreset::None, "" },
	{ PlaceboSigmoidPreset::Default, "default" },
};

static const PlaceboSigmoidPreset placebo_sigmoid_preset_default = PlaceboSigmoidPreset::None;

PlaceboSigmoidPreset Settings::GetPlaceboSigmoidPreset() const
{
	return rdEnum(placebo_settings, "placebo_settings/sigmoid_preset", placebo_sigmoid_preset_values, placebo_sigmoid_preset_default);
}

void Settings::SetPlaceboSigmoidPreset(PlaceboSigmoidPreset preset)
{
	if(placebo_sigmoid_preset_values[preset].isEmpty())
		placebo_settings.remove("placebo_settings/sigmoid_preset");
	else
		placebo_settings.setValue("placebo_settings/sigmoid_preset", placebo_sigmoid_preset_values[preset]);
}

float Settings::GetPlaceboSigmoidCenter() const
{
	return rd<float>(placebo_settings, "placebo_settings/sigmoid_center", 0.75);
}

void Settings::SetPlaceboSigmoidCenter(float center)
{
	wrFloat(placebo_settings, "placebo_settings/sigmoid_center", center, 2);
}

float Settings::GetPlaceboSigmoidSlope() const
{
	return rd<float>(placebo_settings, "placebo_settings/sigmoid_slope", 6.5);
}

void Settings::SetPlaceboSigmoidSlope(float slope)
{
	wrFloat(placebo_settings, "placebo_settings/sigmoid_slope", slope, 1);
}

bool Settings::GetPlaceboColorAdjustmentEnabled() const
{
	return rdYesNo(placebo_settings, "placebo_settings/color_adjustment", true, false);
}

void Settings::SetPlaceboColorAdjustmentEnabled(bool enabled)
{
	wrYesNo(placebo_settings, "placebo_settings/color_adjustment", enabled);
}

static const QMap<PlaceboColorAdjustmentPreset, QString> placebo_color_adjustment_preset_values = {
	{ PlaceboColorAdjustmentPreset::None, "" },
	{ PlaceboColorAdjustmentPreset::Neutral, "neutral" },
};

static const PlaceboColorAdjustmentPreset placebo_color_adjustment_preset_default = PlaceboColorAdjustmentPreset::None;

PlaceboColorAdjustmentPreset Settings::GetPlaceboColorAdjustmentPreset() const
{
	return rdEnum(placebo_settings, "placebo_settings/color_adjustment_preset", placebo_color_adjustment_preset_values, placebo_color_adjustment_preset_default);
}

void Settings::SetPlaceboColorAdjustmentPreset(PlaceboColorAdjustmentPreset preset)
{
	if(placebo_color_adjustment_preset_values[preset].isEmpty())
		placebo_settings.remove("placebo_settings/color_adjustment_preset");
	else
		placebo_settings.setValue("placebo_settings/color_adjustment_preset", placebo_color_adjustment_preset_values[preset]);
}

float Settings::GetPlaceboColorAdjustmentBrightness() const
{
	return rd<float>(placebo_settings, "placebo_settings/brightness", 0.0);
}

void Settings::SetPlaceboColorAdjustmentBrightness(float brightness)
{
	wrFloat(placebo_settings, "placebo_settings/brightness", brightness, 2);
}

float Settings::GetPlaceboColorAdjustmentContrast() const
{
	return rd<float>(placebo_settings, "placebo_settings/contrast", 1.0);
}

void Settings::SetPlaceboColorAdjustmentContrast(float contrast)
{
	wrFloat(placebo_settings, "placebo_settings/contrast", contrast, 1);
}

float Settings::GetPlaceboColorAdjustmentSaturation() const
{
	return rd<float>(placebo_settings, "placebo_settings/saturation", 1.0);
}

void Settings::SetPlaceboColorAdjustmentSaturation(float saturation)
{
	wrFloat(placebo_settings, "placebo_settings/saturation", saturation, 2);
}

float Settings::GetPlaceboColorAdjustmentHue() const
{
	return rd<float>(placebo_settings, "placebo_settings/hue", 0.0);
}

void Settings::SetPlaceboColorAdjustmentHue(float hue)
{
	wrFloat(placebo_settings, "placebo_settings/hue", hue, 2);
}

float Settings::GetPlaceboColorAdjustmentGamma() const
{
	return rd<float>(placebo_settings, "placebo_settings/gamma", 1.0);
}

void Settings::SetPlaceboColorAdjustmentGamma(float gamma)
{
	wrFloat(placebo_settings, "placebo_settings/gamma", gamma, 1);
}

float Settings::GetPlaceboColorAdjustmentTemperature() const
{
	return rd<float>(placebo_settings, "placebo_settings/temperature", 0.0);
}

void Settings::SetPlaceboColorAdjustmentTemperature(float temperature)
{
	wrFloat(placebo_settings, "placebo_settings/temperature", temperature, 3);
}

bool Settings::GetPlaceboPeakDetectionEnabled() const
{
	return rdYesNo(placebo_settings, "placebo_settings/peak_detect", true, false);
}

void Settings::SetPlaceboPeakDetectionEnabled(bool enabled)
{
	wrYesNo(placebo_settings, "placebo_settings/peak_detect", enabled);
}

static const QMap<PlaceboPeakDetectionPreset, QString> placebo_peak_detection_preset_values = {
	{ PlaceboPeakDetectionPreset::None, "" },
	{ PlaceboPeakDetectionPreset::Default, "default" },
	{ PlaceboPeakDetectionPreset::HighQuality, "high_quality" },
};

static const PlaceboPeakDetectionPreset placebo_peak_detection_preset_default = PlaceboPeakDetectionPreset::None;

PlaceboPeakDetectionPreset Settings::GetPlaceboPeakDetectionPreset() const
{
	return rdEnum(placebo_settings, "placebo_settings/peak_detect_preset", placebo_peak_detection_preset_values, placebo_peak_detection_preset_default);
}

void Settings::SetPlaceboPeakDetectionPreset(PlaceboPeakDetectionPreset preset)
{
	if(placebo_peak_detection_preset_values[preset].isEmpty())
		placebo_settings.remove("placebo_settings/peak_detect_preset");
	else
		placebo_settings.setValue("placebo_settings/peak_detect_preset", placebo_peak_detection_preset_values[preset]);
}

float Settings::GetPlaceboPeakDetectionPeakSmoothingPeriod() const
{
	return rd<float>(placebo_settings, "placebo_settings/peak_smoothing_period", 20.0);
}

void Settings::SetPlaceboPeakDetectionPeakSmoothingPeriod(float period)
{
	wrFloat(placebo_settings, "placebo_settings/peak_smoothing_period", period, 1);
}

float Settings::GetPlaceboPeakDetectionSceneThresholdLow() const
{
	return rd<float>(placebo_settings, "placebo_settings/scene_threshold_low", 1.0);
}

void Settings::SetPlaceboPeakDetectionSceneThresholdLow(float threshold_low)
{
	wrFloat(placebo_settings, "placebo_settings/scene_threshold_low", threshold_low, 1);
}

float Settings::GetPlaceboPeakDetectionSceneThresholdHigh() const
{
	return rd<float>(placebo_settings, "placebo_settings/scene_threshold_high", 3.0);
}

void Settings::SetPlaceboPeakDetectionSceneThresholdHigh(float threshold_high)
{
	wrFloat(placebo_settings, "placebo_settings/scene_threshold_high", threshold_high, 1);
}

float Settings::GetPlaceboPeakDetectionPeakPercentile() const
{
	return rd<float>(placebo_settings, "placebo_settings/peak_percentile", static_cast<float>(placebo_peak_percentile_default));
}

void Settings::SetPlaceboPeakDetectionPeakPercentile(float peak)
{
	wrFloat(placebo_settings, "placebo_settings/peak_percentile", peak, 3);
}

float Settings::GetPlaceboPeakDetectionBlackCutoff() const
{
	return rd<float>(placebo_settings, "placebo_settings/black_cutoff", 1.0);
}

void Settings::SetPlaceboPeakDetectionBlackCutoff(float cutoff)
{
	wrFloat(placebo_settings, "placebo_settings/black_cutoff", cutoff, 1);
}

bool Settings::GetPlaceboPeakDetectionAllowDelayedPeak() const
{
	return rdYesNo(placebo_settings, "placebo_settings/allow_delayed_peak", false, false);
}

void Settings::SetPlaceboPeakDetectionAllowDelayedPeak(bool allowed)
{
	wrYesNo(placebo_settings, "placebo_settings/allow_delayed_peak", allowed);
}

bool Settings::GetPlaceboColorMappingEnabled() const
{
	return rdYesNo(placebo_settings, "placebo_settings/color_map", true, false);
}

void Settings::SetPlaceboColorMappingEnabled(bool enabled)
{
	wrYesNo(placebo_settings, "placebo_settings/color_map", enabled);
}

static const QMap<PlaceboColorMappingPreset, QString> placebo_color_mapping_preset_values = {
	{ PlaceboColorMappingPreset::None, "" },
	{ PlaceboColorMappingPreset::Default, "default" },
	{ PlaceboColorMappingPreset::HighQuality, "high_quality" },
};

static const PlaceboColorMappingPreset placebo_color_mapping_default = PlaceboColorMappingPreset::None;

PlaceboColorMappingPreset Settings::GetPlaceboColorMappingPreset() const
{
	return rdEnum(placebo_settings, "placebo_settings/color_map_preset", placebo_color_mapping_preset_values, placebo_color_mapping_default);
}

void Settings::SetPlaceboColorMappingPreset(PlaceboColorMappingPreset preset)
{
	if(placebo_color_mapping_preset_values[preset].isEmpty())
		placebo_settings.remove("placebo_settings/color_map_preset");
	else
		placebo_settings.setValue("placebo_settings/color_map_preset", placebo_color_mapping_preset_values[preset]);
}

static const QMap<PlaceboGamutMappingFunction, QString> placebo_gamut_mapping_function_values = {
	{ PlaceboGamutMappingFunction::Clip, "clip" },
	{ PlaceboGamutMappingFunction::Perceptual, "perceptual" },
	{ PlaceboGamutMappingFunction::SoftClip, "softclip" },
	{ PlaceboGamutMappingFunction::Relative, "relative" },
	{ PlaceboGamutMappingFunction::Saturation, "saturation" },
	{ PlaceboGamutMappingFunction::Absolute, "absolute" },
	{ PlaceboGamutMappingFunction::Desaturate, "desaturate" },
	{ PlaceboGamutMappingFunction::Darken, "darken" },
	{ PlaceboGamutMappingFunction::Highlight, "highlight" },
	{ PlaceboGamutMappingFunction::Linear, "linear" },
};

static const PlaceboGamutMappingFunction placebo_gamut_mapping_function_default = PlaceboGamutMappingFunction::Perceptual;

PlaceboGamutMappingFunction Settings::GetPlaceboGamutMappingFunction() const
{
	return rdEnum(placebo_settings, "placebo_settings/gamut_mapping", placebo_gamut_mapping_function_values, placebo_gamut_mapping_function_default);
}

void Settings::SetPlaceboGamutMappingFunction(PlaceboGamutMappingFunction function)
{
	placebo_settings.setValue("placebo_settings/gamut_mapping", placebo_gamut_mapping_function_values[function]);
}

float Settings::GetPlaceboGamutMappingPerceptualDeadzone() const
{
	return rd<float>(placebo_settings, "placebo_settings/perceptual_deadzone", 0.30);
}

void Settings::SetPlaceboGamutMappingPerceptualDeadzone(float deadzone)
{
	wrFloat(placebo_settings, "placebo_settings/perceptual_deadzone", deadzone, 2);
}

float Settings::GetPlaceboGamutMappingPerceptualStrength() const
{
	return rd<float>(placebo_settings, "placebo_settings/perceptual_strength", 0.80);
}

void Settings::SetPlaceboGamutMappingPerceptualStrength(float strength)
{
	wrFloat(placebo_settings, "placebo_settings/perceptual_strength", strength, 2);
}

float Settings::GetPlaceboGamutMappingColorimetricGamma() const
{
	return rd<float>(placebo_settings, "placebo_settings/colorimetric_gamma", 1.80);
}

void Settings::SetPlaceboGamutMappingColorimetricGamma(float gamma)
{
	wrFloat(placebo_settings, "placebo_settings/colorimetric_gamma", gamma, 2);
}

float Settings::GetPlaceboGamutMappingSoftClipKnee() const
{
	return rd<float>(placebo_settings, "placebo_settings/softclip_knee", 0.70);
}

void Settings::SetPlaceboGamutMappingSoftClipKnee(float knee)
{
	wrFloat(placebo_settings, "placebo_settings/softclip_knee", knee, 2);
}

float Settings::GetPlaceboGamutMappingSoftClipDesat() const
{
	return rd<float>(placebo_settings, "placebo_settings/softclip_desat", 0.35);
}

void Settings::SetPlaceboGamutMappingSoftClipDesat(float strength)
{
	wrFloat(placebo_settings, "placebo_settings/softclip_desat", strength, 2);
}

int Settings::GetPlaceboGamutMappingLut3dSizeI() const
{
	return rd<int>(placebo_settings, "placebo_settings/lut3d_size_I", 48);
}

void Settings::SetPlaceboGamutMappingLut3dSizeI(int size)
{
	placebo_settings.setValue("placebo_settings/lut3d_size_I", size);
}

int Settings::GetPlaceboGamutMappingLut3dSizeC() const
{
	return rd<int>(placebo_settings, "placebo_settings/lut3d_size_C", 32);
}

void Settings::SetPlaceboGamutMappingLut3dSizeC(int size)
{
	placebo_settings.setValue("placebo_settings/lut3d_size_C", size);
}

int Settings::GetPlaceboGamutMappingLut3dSizeH() const
{
	return rd<int>(placebo_settings, "placebo_settings/lut3d_size_h", 256);
}

void Settings::SetPlaceboGamutMappingLut3dSizeH(int size)
{
	placebo_settings.setValue("placebo_settings/lut3d_size_h", size);
}

bool Settings::GetPlaceboGamutMappingLut3dTricubicEnabled() const
{
	return rdYesNo(placebo_settings, "placebo_settings/lut3d_tricubic", false, false);
}

void Settings::SetPlaceboGamutMappingLut3dTricubicEnabled(bool enabled)
{
	wrYesNo(placebo_settings, "placebo_settings/lut3d_tricubic", enabled);
}

bool Settings::GetPlaceboGamutMappingGamutExpansionEnabled() const
{
	return rdYesNo(placebo_settings, "placebo_settings/gamut_expansion", false, false);
}

void Settings::SetPlaceboGamutMappingGamutExpansionEnabled(bool enabled)
{
	wrYesNo(placebo_settings, "placebo_settings/gamut_expansion", enabled);
}

static const QMap<PlaceboToneMappingFunction, QString> placebo_tone_mapping_function_values = {
	{ PlaceboToneMappingFunction::Clip, "clip" },
	{ PlaceboToneMappingFunction::Spline, "spline" },
	{ PlaceboToneMappingFunction::St209440, "st2094-40" },
	{ PlaceboToneMappingFunction::St209410, "st2094-10" },
	{ PlaceboToneMappingFunction::Bt2390, "bt2390" },
	{ PlaceboToneMappingFunction::Bt2446a, "bt2446a" },
	{ PlaceboToneMappingFunction::Reinhard, "reinhard" },
	{ PlaceboToneMappingFunction::Mobius, "mobius" },
	{ PlaceboToneMappingFunction::Hable, "hable" },
	{ PlaceboToneMappingFunction::Gamma, "gamma" },
	{ PlaceboToneMappingFunction::Linear, "linear" },
	{ PlaceboToneMappingFunction::LinearLight, "linearlight" },
};

static const PlaceboToneMappingFunction placebo_tone_mapping_function_default = PlaceboToneMappingFunction::Spline;

PlaceboToneMappingFunction Settings::GetPlaceboToneMappingFunction() const
{
	return rdEnum(placebo_settings, "placebo_settings/tone_mapping", placebo_tone_mapping_function_values, placebo_tone_mapping_function_default);
}

void Settings::SetPlaceboToneMappingFunction(PlaceboToneMappingFunction function)
{
	placebo_settings.setValue("placebo_settings/tone_mapping", placebo_tone_mapping_function_values[function]);
}

float Settings::GetPlaceboToneMappingKneeAdaptation() const
{
	return rd<float>(placebo_settings, "placebo_settings/knee_adaptation", 0.4);
}

void Settings::SetPlaceboToneMappingKneeAdaptation(float knee)
{
	wrFloat(placebo_settings, "placebo_settings/knee_adaptation", knee, 2);
}

float Settings::GetPlaceboToneMappingKneeMinimum() const
{
	return rd<float>(placebo_settings, "placebo_settings/knee_minimum", 0.1);
}

void Settings::SetPlaceboToneMappingKneeMinimum(float knee)
{
	wrFloat(placebo_settings, "placebo_settings/knee_minimum", knee, 2);
}

float Settings::GetPlaceboToneMappingKneeMaximum() const
{
	return rd<float>(placebo_settings, "placebo_settings/knee_maximum", 0.8);
}

void Settings::SetPlaceboToneMappingKneeMaximum(float knee)
{
	wrFloat(placebo_settings, "placebo_settings/knee_maximum", knee, 2);
}

float Settings::GetPlaceboToneMappingKneeDefault() const
{
	return rd<float>(placebo_settings, "placebo_settings/knee_default", 0.4);
}

void Settings::SetPlaceboToneMappingKneeDefault(float knee)
{
	wrFloat(placebo_settings, "placebo_settings/knee_default", knee, 2);
}

float Settings::GetPlaceboToneMappingKneeOffset() const
{
	return rd<float>(placebo_settings, "placebo_settings/knee_offset", 1.0);
}

void Settings::SetPlaceboToneMappingKneeOffset(float knee)
{
	wrFloat(placebo_settings, "placebo_settings/knee_offset", knee, 2);
}

float Settings::GetPlaceboToneMappingSlopeTuning() const
{
	return rd<float>(placebo_settings, "placebo_settings/slope_tuning", 1.5);
}

void Settings::SetPlaceboToneMappingSlopeTuning(float slope)
{
	wrFloat(placebo_settings, "placebo_settings/slope_tuning", slope, 1);
}

float Settings::GetPlaceboToneMappingSlopeOffset() const
{
	return rd<float>(placebo_settings, "placebo_settings/slope_offset", 0.2);
}

void Settings::SetPlaceboToneMappingSlopeOffset(float offset)
{
	wrFloat(placebo_settings, "placebo_settings/slope_offset", offset, 2);
}

float Settings::GetPlaceboToneMappingSplineContrast() const
{
	return rd<float>(placebo_settings, "placebo_settings/spline_contrast", 0.5);
}

void Settings::SetPlaceboToneMappingSplineContrast(float contrast)
{
	wrFloat(placebo_settings, "placebo_settings/spline_contrast", contrast, 2);
}

float Settings::GetPlaceboToneMappingReinhardContrast() const
{
	return rd<float>(placebo_settings, "placebo_settings/reinhard_contrast", 0.5);
}

void Settings::SetPlaceboToneMappingReinhardContrast(float contrast)
{
	wrFloat(placebo_settings, "placebo_settings/reinhard_contrast", contrast, 2);
}

float Settings::GetPlaceboToneMappingLinearKnee() const
{
	return rd<float>(placebo_settings, "placebo_settings/linear_knee", 0.3);
}

void Settings::SetPlaceboToneMappingLinearKnee(float knee)
{
	wrFloat(placebo_settings, "placebo_settings/linear_knee", knee, 2);
}

float Settings::GetPlaceboToneMappingExposure() const
{
	return rd<float>(placebo_settings, "placebo_settings/exposure", 1.0);
}

void Settings::SetPlaceboToneMappingExposure(float exposure)
{
	wrFloat(placebo_settings, "placebo_settings/exposure", exposure, 1);
}

bool Settings::GetPlaceboToneMappingInverseToneMappingEnabled() const
{
	return rdYesNo(placebo_settings, "placebo_settings/inverse_tone_mapping", false, false);
}

void Settings::SetPlaceboToneMappingInverseToneMappingEnabled(bool enabled)
{
	wrYesNo(placebo_settings, "placebo_settings/inverse_tone_mapping", enabled);
}

static const QMap<PlaceboToneMappingMetadata, QString> placebo_tone_mapping_metadata_values = {
	{ PlaceboToneMappingMetadata::Any, "any" },
	{ PlaceboToneMappingMetadata::None, "none" },
	{ PlaceboToneMappingMetadata::Hdr10, "hdr10" },
	{ PlaceboToneMappingMetadata::Hdr10Plus, "hdr10plus" },
	{ PlaceboToneMappingMetadata::CieY, "cie_y" },
};

static const PlaceboToneMappingMetadata placebo_tone_mapping_metadata_default = PlaceboToneMappingMetadata::Any;

PlaceboToneMappingMetadata Settings::GetPlaceboToneMappingMetadata() const
{
	return rdEnum(placebo_settings, "placebo_settings/tone_map_metadata", placebo_tone_mapping_metadata_values, placebo_tone_mapping_metadata_default);
}

void Settings::SetPlaceboToneMappingMetadata(PlaceboToneMappingMetadata function)
{
	placebo_settings.setValue("placebo_settings/tone_map_metadata", placebo_tone_mapping_metadata_values[function]);
}

int Settings::GetPlaceboToneMappingToneLutSize() const
{
	return rd<int>(placebo_settings, "placebo_settings/tone_lut_size", 256);
}

void Settings::SetPlaceboToneMappingToneLutSize(int size)
{
	placebo_settings.setValue("placebo_settings/tone_lut_size", size);
}

float Settings::GetPlaceboToneMappingContrastRecovery() const
{
	return rd<float>(placebo_settings, "placebo_settings/contrast_recovery", static_cast<float>(placebo_contrast_recovery_default));
}

void Settings::SetPlaceboToneMappingContrastRecovery(float recovery)
{
	wrFloat(placebo_settings, "placebo_settings/contrast_recovery", recovery, 2);
}

float Settings::GetPlaceboToneMappingContrastSmoothness() const
{
	return rd<float>(placebo_settings, "placebo_settings/contrast_smoothness", 3.5);
}

void Settings::SetPlaceboToneMappingContrastSmoothness(float smoothness)
{
	wrFloat(placebo_settings, "placebo_settings/contrast_smoothness", smoothness, 1);
}

void Settings::LoadProfiles()
{
	profiles.clear();
	int count = default_settings.beginReadArray("profiles");
	for(int i = 0; i<count; i++)
	{
		default_settings.setArrayIndex(i);
		profiles.append(default_settings.value("settings/profile_name").toString());
	}
	default_settings.endArray();
}

void Settings::SaveProfiles()
{
	default_settings.beginWriteArray("profiles");
	for(int i = 0; i<profiles.size(); i++)
	{
		default_settings.setArrayIndex(i);
		default_settings.setValue("settings/profile_name", profiles[i]);
	}
	default_settings.endArray();
}

std::array<uint, 4> Settings::GetDpadTouchShortcuts() const
{
	return { GetDpadTouchShortcut1(), GetDpadTouchShortcut2(), GetDpadTouchShortcut3(), GetDpadTouchShortcut4() };
}

std::array<uint, 4> Settings::GetStreamMenuShortcuts() const
{
	return { GetStreamMenuShortcut1(), GetStreamMenuShortcut2(), GetStreamMenuShortcut3(), GetStreamMenuShortcut4() };
}

uint32_t Settings::ShortcutButtonMask(const std::array<uint, 4> &shortcuts)
{
	uint32_t mask = 0;
	for(uint shortcut : shortcuts)
	{
		if(shortcut > 0)
			mask |= 1 << (shortcut - 1);
	}
	return mask;
}

QString Settings::ShortcutButtonString(const std::array<uint, 4> &shortcuts)
{
	QString shortcut_string = "";
	for(uint shortcut : shortcuts)
	{
		if(!shortcut)
			continue;
		if(!shortcut_string.isEmpty())
			shortcut_string.append("+");
		shortcut_string.append(GetChiakiControllerButtonName(1 << (shortcut - 1)));
	}
	return shortcut_string;
}

void Settings::DeleteProfile(QString profile)
{
	// 清空被删 profile 的全部分组（主机、映射、keymap 等），不再把当前 profile 的数据写进去
	QSettings delete_profile(QCoreApplication::organizationName(), QStringLiteral("%1-%2").arg(QCoreApplication::applicationName(), profile));
	delete_profile.clear();
	profiles.removeOne(profile);
	SaveProfiles();
	emit ProfilesUpdated();
	// 与原先一致：从当前 profile 重新加载（删的若正是当前 profile，结果为空）
	LoadRegisteredHosts();
	LoadHiddenHosts();
	LoadManualHosts();
	LoadControllerMappings();
}

void Settings::LoadRegisteredHosts(QSettings *qsettings)
{
	if(!qsettings)
		qsettings = &settings;
	registered_hosts.clear();

	int count = qsettings->beginReadArray("registered_hosts");
	for(int i=0; i<count; i++)
	{
		qsettings->setArrayIndex(i);
		RegisteredHost host = RegisteredHost::LoadFromSettings(qsettings);
		registered_hosts[host.GetServerMAC()] = host;
	}
	qsettings->endArray();
	RebuildDerivedHostIndexes();
	emit RegisteredHostsUpdated();
}

void Settings::RebuildDerivedHostIndexes()
{
	// 昵称索引和 PS4 计数都由 registered_hosts 推导，增删后整体重算
	nickname_registered_hosts.clear();
	ps4s_registered = 0;
	for(const auto &host : registered_hosts)
	{
		nickname_registered_hosts[host.GetServerNickname()] = host;
		if(!chiaki_target_is_ps5(host.GetTarget()))
			ps4s_registered++;
	}
}

void Settings::SaveRegisteredHosts(QSettings *qsettings)
{
	if(!qsettings)
		qsettings = &settings;
	qsettings->beginWriteArray("registered_hosts");
	int i=0;
	for(const auto &host : registered_hosts)
	{
		qsettings->setArrayIndex(i);
		host.SaveToSettings(qsettings);
		i++;
	}
	qsettings->endArray();
}

void Settings::AddRegisteredHost(const RegisteredHost &host)
{
	registered_hosts[host.GetServerMAC()] = host;
	RebuildDerivedHostIndexes();
	SaveRegisteredHosts();
	emit RegisteredHostsUpdated();
}

void Settings::RemoveRegisteredHost(const HostMAC &mac)
{
	if(!registered_hosts.contains(mac))
		return;
	registered_hosts.remove(mac);
	RebuildDerivedHostIndexes();
	SaveRegisteredHosts();
	emit RegisteredHostsUpdated();
}

void Settings::LoadHiddenHosts(QSettings *qsettings)
{
	if(!qsettings)
		qsettings = &settings;
	hidden_hosts.clear();
	int count = qsettings->beginReadArray("hidden_hosts");
	for(int i=0; i<count; i++)
	{
		qsettings->setArrayIndex(i);
		HiddenHost host = HiddenHost::LoadFromSettings(qsettings);
		hidden_hosts[host.GetMAC()] = host;
	}
	qsettings->endArray();
	emit HiddenHostsUpdated();
}

void Settings::SaveHiddenHosts(QSettings *qsettings)
{
	if(!qsettings)
		qsettings = &settings;
	qsettings->beginWriteArray("hidden_hosts");
	int i=0;
	for(const auto &host : hidden_hosts)
	{
		qsettings->setArrayIndex(i);
		host.SaveToSettings(qsettings);
		i++;
	}
	qsettings->endArray();
}

void Settings::AddHiddenHost(const HiddenHost &host)
{
	hidden_hosts[host.GetMAC()] = host;
	SaveHiddenHosts();
	emit HiddenHostsUpdated();
}

void Settings::RemoveHiddenHost(const HostMAC &mac)
{
	if(!hidden_hosts.contains(mac))
		return;
	hidden_hosts.remove(mac);
	SaveHiddenHosts();
	emit HiddenHostsUpdated();
}

void Settings::LoadManualHosts(QSettings *qsettings)
{
	if(!qsettings)
		qsettings = &settings;
	manual_hosts.clear();

	int count = qsettings->beginReadArray("manual_hosts");
	for(int i=0; i<count; i++)
	{
		qsettings->setArrayIndex(i);
		ManualHost host = ManualHost::LoadFromSettings(qsettings);
		if(host.GetID() < 0)
			continue;
		if(manual_hosts_id_next <= host.GetID())
			manual_hosts_id_next = host.GetID() + 1;
		manual_hosts[host.GetID()] = host;
	}
	qsettings->endArray();
	emit ManualHostsUpdated();
}

void Settings::SaveManualHosts(QSettings *qsettings)
{
	if(!qsettings)
		qsettings = &settings;
	qsettings->beginWriteArray("manual_hosts");
	int i=0;
	for(const auto &host : manual_hosts)
	{
		qsettings->setArrayIndex(i);
		host.SaveToSettings(qsettings);
		i++;
	}
	qsettings->endArray();
}

int Settings::SetManualHost(const ManualHost &host)
{
	int id = host.GetID();
	if(id < 0)
		id = manual_hosts_id_next++;
	ManualHost save_host(id, host);
	manual_hosts[id] = std::move(save_host);
	SaveManualHosts();
	emit ManualHostsUpdated();
	return id;
}

void Settings::RemoveManualHost(int id)
{
	manual_hosts.remove(id);
	SaveManualHosts();
	emit ManualHostsUpdated();
}

void Settings::SetControllerMapping(const QString &vidpid, const QString &mapping)
{
	controller_mappings.insert(vidpid, mapping);
	SaveControllerMappings();
	emit ControllerMappingsUpdated();
}

void Settings::RemoveControllerMapping(const QString &vidpid)
{
	controller_mappings.remove(vidpid);
	SaveControllerMappings();
	emit ControllerMappingsUpdated();
}

void Settings::LoadControllerMappings(QSettings *qsettings)
{
	if(!qsettings)
		qsettings = &settings;
	controller_mappings.clear();

	int count = qsettings->beginReadArray("controller_mappings");
	for(int i=0; i<count; i++)
	{
		qsettings->setArrayIndex(i);
		QString vidpid = qsettings->value("vidpid").toString();
		controller_mappings.insert(vidpid, qsettings->value("controller_mapping").toString());
	}
	qsettings->endArray();
	emit ControllerMappingsUpdated();
}

void Settings::SaveControllerMappings(QSettings *qsettings)
{
	if(!qsettings)
		qsettings = &settings;
	qsettings->beginWriteArray("controller_mappings");
	int i=0;
	QMapIterator<QString, QString> j(controller_mappings);
	while (j.hasNext()) {
		qsettings->setArrayIndex(i);
		j.next();
		qsettings->setValue("vidpid", j.key());
		qsettings->setValue("controller_mapping", j.value());
		i++;
	}
	qsettings->endArray();
}

// 按钮的英文原名：既用作 QSettings 键名（必须固定、不能翻译），也是界面显示名的翻译源
static const char *ControllerButtonSourceName(int button)
{
	switch(button)
	{
		case CHIAKI_CONTROLLER_BUTTON_CROSS      : return QT_TRANSLATE_NOOP("Settings", "Cross");
		case CHIAKI_CONTROLLER_BUTTON_MOON       : return QT_TRANSLATE_NOOP("Settings", "Moon");
		case CHIAKI_CONTROLLER_BUTTON_BOX        : return QT_TRANSLATE_NOOP("Settings", "Box");
		case CHIAKI_CONTROLLER_BUTTON_PYRAMID    : return QT_TRANSLATE_NOOP("Settings", "Pyramid");
		case CHIAKI_CONTROLLER_BUTTON_DPAD_LEFT  : return QT_TRANSLATE_NOOP("Settings", "D-Pad Left");
		case CHIAKI_CONTROLLER_BUTTON_DPAD_RIGHT : return QT_TRANSLATE_NOOP("Settings", "D-Pad Right");
		case CHIAKI_CONTROLLER_BUTTON_DPAD_UP    : return QT_TRANSLATE_NOOP("Settings", "D-Pad Up");
		case CHIAKI_CONTROLLER_BUTTON_DPAD_DOWN  : return QT_TRANSLATE_NOOP("Settings", "D-Pad Down");
		case CHIAKI_CONTROLLER_BUTTON_L1         : return QT_TRANSLATE_NOOP("Settings", "L1");
		case CHIAKI_CONTROLLER_BUTTON_R1         : return QT_TRANSLATE_NOOP("Settings", "R1");
		case CHIAKI_CONTROLLER_BUTTON_L3         : return QT_TRANSLATE_NOOP("Settings", "L3");
		case CHIAKI_CONTROLLER_BUTTON_R3         : return QT_TRANSLATE_NOOP("Settings", "R3");
		case CHIAKI_CONTROLLER_BUTTON_OPTIONS    : return QT_TRANSLATE_NOOP("Settings", "Options");
		case CHIAKI_CONTROLLER_BUTTON_SHARE      : return QT_TRANSLATE_NOOP("Settings", "Share");
		case CHIAKI_CONTROLLER_BUTTON_TOUCHPAD   : return QT_TRANSLATE_NOOP("Settings", "Touchpad");
		case CHIAKI_CONTROLLER_BUTTON_PS         : return QT_TRANSLATE_NOOP("Settings", "PS");
		case CHIAKI_CONTROLLER_ANALOG_BUTTON_L2  : return QT_TRANSLATE_NOOP("Settings", "L2");
		case CHIAKI_CONTROLLER_ANALOG_BUTTON_R2  : return QT_TRANSLATE_NOOP("Settings", "R2");
		case static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_X_UP)    : return QT_TRANSLATE_NOOP("Settings", "Left Stick Right");
		case static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_Y_UP)    : return QT_TRANSLATE_NOOP("Settings", "Left Stick Up");
		case static_cast<int>(ControllerButtonExt::ANALOG_STICK_RIGHT_X_UP)   : return QT_TRANSLATE_NOOP("Settings", "Right Stick Right");
		case static_cast<int>(ControllerButtonExt::ANALOG_STICK_RIGHT_Y_UP)   : return QT_TRANSLATE_NOOP("Settings", "Right Stick Up");
		case static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_X_DOWN)  : return QT_TRANSLATE_NOOP("Settings", "Left Stick Left");
		case static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_Y_DOWN)  : return QT_TRANSLATE_NOOP("Settings", "Left Stick Down");
		case static_cast<int>(ControllerButtonExt::ANALOG_STICK_RIGHT_X_DOWN) : return QT_TRANSLATE_NOOP("Settings", "Right Stick Left");
		case static_cast<int>(ControllerButtonExt::ANALOG_STICK_RIGHT_Y_DOWN) : return QT_TRANSLATE_NOOP("Settings", "Right Stick Down");
		case static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_X) : return QT_TRANSLATE_NOOP("Settings", "Left Stick X");
		case static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_Y) : return QT_TRANSLATE_NOOP("Settings", "Left Stick Y");
		case static_cast<int>(ControllerButtonExt::ANALOG_STICK_RIGHT_X) : return QT_TRANSLATE_NOOP("Settings", "Right Stick X");
		case static_cast<int>(ControllerButtonExt::ANALOG_STICK_RIGHT_Y) : return QT_TRANSLATE_NOOP("Settings", "Right Stick Y");
		case static_cast<int>(ControllerButtonExt::MISC1) : return QT_TRANSLATE_NOOP("Settings", "MIC");
		default: return nullptr;
	}
}

QString Settings::GetChiakiControllerButtonName(int button)
{
	const char *name = ControllerButtonSourceName(button);
	return name ? QCoreApplication::translate("Settings", name) : QStringLiteral("Unknown");
}

static QString ControllerButtonSettingsKey(int button)
{
	const char *name = ControllerButtonSourceName(button);
	QString key = name ? QString::fromLatin1(name) : QStringLiteral("Unknown");
	return QStringLiteral("keymap/") + key.replace(' ', '_').toLower();
}

void Settings::SetControllerButtonMapping(int chiaki_button, Qt::Key key)
{
	settings.setValue(ControllerButtonSettingsKey(chiaki_button), QKeySequence(key).toString());
}

// 默认键盘映射，GetControllerMapping/ClearKeyMapping 共用
static const QMap<int, Qt::Key> &DefaultKeyMap()
{
	static const QMap<int, Qt::Key> default_key_map =
	{
		{CHIAKI_CONTROLLER_BUTTON_CROSS     , Qt::Key::Key_Return},
		{CHIAKI_CONTROLLER_BUTTON_MOON      , Qt::Key::Key_Backspace},
		{CHIAKI_CONTROLLER_BUTTON_BOX       , Qt::Key::Key_Backslash},
		{CHIAKI_CONTROLLER_BUTTON_PYRAMID   , Qt::Key::Key_C},
		{CHIAKI_CONTROLLER_BUTTON_DPAD_LEFT , Qt::Key::Key_Left},
		{CHIAKI_CONTROLLER_BUTTON_DPAD_RIGHT, Qt::Key::Key_Right},
		{CHIAKI_CONTROLLER_BUTTON_DPAD_UP   , Qt::Key::Key_Up},
		{CHIAKI_CONTROLLER_BUTTON_DPAD_DOWN , Qt::Key::Key_Down},
		{CHIAKI_CONTROLLER_BUTTON_L1        , Qt::Key::Key_2},
		{CHIAKI_CONTROLLER_BUTTON_R1        , Qt::Key::Key_3},
		{CHIAKI_CONTROLLER_BUTTON_L3        , Qt::Key::Key_5},
		{CHIAKI_CONTROLLER_BUTTON_R3        , Qt::Key::Key_6},
		{CHIAKI_CONTROLLER_BUTTON_OPTIONS   , Qt::Key::Key_O},
		{CHIAKI_CONTROLLER_BUTTON_SHARE     , Qt::Key::Key_F},
		{CHIAKI_CONTROLLER_BUTTON_TOUCHPAD  , Qt::Key::Key_T},
		{CHIAKI_CONTROLLER_BUTTON_PS        , Qt::Key::Key_Escape},
		{CHIAKI_CONTROLLER_ANALOG_BUTTON_L2 , Qt::Key::Key_1},
		{CHIAKI_CONTROLLER_ANALOG_BUTTON_R2 , Qt::Key::Key_4},
		{static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_X_UP)   , Qt::Key::Key_BracketRight},
		{static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_X_DOWN) , Qt::Key::Key_BracketLeft},
		{static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_Y_UP)   , Qt::Key::Key_Insert},
		{static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_Y_DOWN) , Qt::Key::Key_Delete},
		{static_cast<int>(ControllerButtonExt::ANALOG_STICK_RIGHT_X_UP)  , Qt::Key::Key_Equal},
		{static_cast<int>(ControllerButtonExt::ANALOG_STICK_RIGHT_X_DOWN), Qt::Key::Key_Minus},
		{static_cast<int>(ControllerButtonExt::ANALOG_STICK_RIGHT_Y_UP)  , Qt::Key::Key_PageUp},
		{static_cast<int>(ControllerButtonExt::ANALOG_STICK_RIGHT_Y_DOWN), Qt::Key::Key_PageDown}
	};
	return default_key_map;
}

QMap<int, Qt::Key> Settings::GetControllerMapping()
{
	// Initialize with default values
	QMap<int, Qt::Key> result = DefaultKeyMap();

	// Then fill in from settings
	auto chiaki_buttons = result.keys();
	for(auto chiaki_button : chiaki_buttons)
	{
		const QString key_name = ControllerButtonSettingsKey(chiaki_button);
		if(settings.contains(key_name))
			result[static_cast<int>(chiaki_button)] = QKeySequence(settings.value(key_name).toString())[0].key();
	}

	return result;
}

void Settings::ClearKeyMapping()
{
	// 只用默认表的按钮集合
	const auto chiaki_buttons = DefaultKeyMap().keys();
	for(auto chiaki_button : chiaki_buttons)
	{
		const QString key_name = ControllerButtonSettingsKey(chiaki_button);
		if(settings.contains(key_name))
			settings.remove(key_name);
	}
}

QMap<Qt::Key, int> Settings::GetControllerMappingForDecoding()
{
	auto map = GetControllerMapping();
	QMap<Qt::Key, int> result;
	for(auto it = map.begin(); it != map.end(); ++it)
	{
		result[it.value()] = it.key();
	}
	return result;
}
