// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL

#include <translation.h>

#include <QCoreApplication>
#include <QFile>
#include <QLocale>
#include <QLibraryInfo>
#include <QPointer>
#include <QQmlEngine>
#include <QTranslator>

namespace
{
	struct Language
	{
		const char *code;
		const char *name;
	};

	// 新增语言：在这里加一行，并放入 gui/translations/chiaki_<code>.ts 与 .qm
	const Language kLanguages[] = {
		{ "en", "English" },
		{ "zh_CN", "简体中文" },
		{ "zh_TW", "繁體中文" },
	};

	QTranslator *app_translator = nullptr;
	QTranslator *qt_translator = nullptr;
	QPointer<QQmlEngine> qml_engine;
	QString effective_language = QStringLiteral("en");

	bool HasTranslation(const QString &code)
	{
		return QFile::exists(QStringLiteral(":/translations/chiaki_%1.qm").arg(code));
	}

	// 把系统语言映射到我们提供的语言代码
	QString ResolveSystemLanguage()
	{
		const QLocale system = QLocale::system();

		// 中文按书写系统区分简繁：zh-Hant / 台湾 / 香港 / 澳门 → 繁体，其余 → 简体
		for(const QString &ui : system.uiLanguages())
		{
			QLocale l(ui);
			if(l.language() == QLocale::Chinese)
			{
				bool traditional = l.script() == QLocale::TraditionalChineseScript
					|| l.territory() == QLocale::Taiwan
					|| l.territory() == QLocale::HongKong
					|| l.territory() == QLocale::Macao;
				return traditional ? QStringLiteral("zh_TW") : QStringLiteral("zh_CN");
			}

			// 其它语言：先试完整名（如 pt_BR），再试语言名（如 ja）
			QString full = l.name();
			if(HasTranslation(full))
				return full;
			QString lang = full.section('_', 0, 0);
			if(HasTranslation(lang))
				return lang;
			if(l.language() == QLocale::English)
				return QStringLiteral("en");
		}
		return QStringLiteral("en");
	}
}

QVariantList ChiakiTranslation::AvailableLanguages()
{
	QVariantList result;
	for(const Language &lang : kLanguages)
	{
		QString code = QString::fromLatin1(lang.code);
		if(code != QLatin1String("en") && !HasTranslation(code))
			continue;
		QVariantMap m;
		m["code"] = code;
		m["name"] = QString::fromUtf8(lang.name);
		result.append(m);
	}
	return result;
}

QString ChiakiTranslation::EffectiveLanguage()
{
	return effective_language;
}

void ChiakiTranslation::Apply(const QString &code)
{
	QCoreApplication *app = QCoreApplication::instance();
	if(!app)
		return;

	if(app_translator)
	{
		app->removeTranslator(app_translator);
		delete app_translator;
		app_translator = nullptr;
	}
	if(qt_translator)
	{
		app->removeTranslator(qt_translator);
		delete qt_translator;
		qt_translator = nullptr;
	}

	QString target = code.isEmpty() ? ResolveSystemLanguage() : code;
	if(target != QLatin1String("en") && !HasTranslation(target))
		target = QStringLiteral("en");
	effective_language = target;

	if(target != QLatin1String("en"))
	{
		app_translator = new QTranslator(app);
		if(app_translator->load(QStringLiteral(":/translations/chiaki_%1.qm").arg(target)))
			app->installTranslator(app_translator);

		// Qt 自带控件文本（若系统/部署里带了 qtbase 翻译就顺便用上）
		qt_translator = new QTranslator(app);
		if(qt_translator->load(QLocale(target), QStringLiteral("qtbase"), QStringLiteral("_"),
					QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
			app->installTranslator(qt_translator);
	}

	if(qml_engine)
		qml_engine->retranslate();
}

void ChiakiTranslation::SetQmlEngine(QQmlEngine *engine)
{
	qml_engine = engine;
}
