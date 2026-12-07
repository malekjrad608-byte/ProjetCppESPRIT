#pragma once
#include <QString>
namespace Invoice {
QString escape(const QString &text);
bool writeDocument(const QString &path,const QString &html,const QString &title,QString *error=nullptr);
}
