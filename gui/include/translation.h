// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL

#ifndef CHIAKI_TRANSLATION_H
#define CHIAKI_TRANSLATION_H

#include <QString>
#include <QVariantList>

class QQmlEngine;

// 界面多语言：.qm 编译进资源 :/translations/chiaki_<code>.qm
// 语言代码为空字符串表示“跟随系统”
namespace ChiakiTranslation
{
	// 可选语言列表，每项 {code, name}，name 为该语言的本地名称
	QVariantList AvailableLanguages();

	// 实际生效的语言代码（"" 自动时解析为系统匹配到的语言，未匹配为 "en"）
	QString EffectiveLanguage();

	// 安装对应翻译；可在运行中反复调用以热切换
	void Apply(const QString &code);

	// 注册 QML 引擎，切换语言后自动 retranslate
	void SetQmlEngine(QQmlEngine *engine);
}

#endif // CHIAKI_TRANSLATION_H
