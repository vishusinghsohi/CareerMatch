#pragma once

#include "core/Education.h"
#include "core/Skill.h"

#include <QColor>
#include <QString>

#include <string>

class QComboBox;
class QFrame;
class QLabel;
class QVBoxLayout;
class QWidget;

namespace ui {

inline QString toQ(const std::string& s) { return QString::fromStdString(s); }
inline std::string toStd(const QString& s) { return s.trimmed().toStdString(); }

QString percent(double fraction);      // 0.833 -> "83%"
QString years(double years);           // 2 -> "2 years"

// A white rounded panel; returns the frame and its content layout.
QFrame* makeCard(QVBoxLayout** contentLayout, QWidget* parent = nullptr);
QWidget* makePageHeader(const QString& title, const QString& subtitle, QWidget* parent = nullptr);
QLabel* makeSectionLabel(const QString& text, QWidget* parent = nullptr);
QLabel* makeMutedLabel(const QString& text, QWidget* parent = nullptr);

void fillEducationCombo(QComboBox* combo);
void fillImportanceCombo(QComboBox* combo);
void selectComboData(QComboBox* combo, int value);

} // namespace ui
