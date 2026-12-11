#include "ui/UiHelpers.h"

#include "core/MatchResult.h"

#include <QComboBox>
#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>

#include <cmath>

namespace ui {

QString percent(double fraction)
{
    return QStringLiteral("%1%").arg(std::lround(fraction * 100.0));
}

QString years(double y)
{
    return toQ(cm::formatYears(y));
}

QFrame* makeCard(QVBoxLayout** contentLayout, QWidget* parent)
{
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("card"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(10);
    if (contentLayout)
        *contentLayout = layout;
    return card;
}

QWidget* makePageHeader(const QString& title, const QString& subtitle, QWidget* parent)
{
    auto* w = new QWidget(parent);
    auto* layout = new QVBoxLayout(w);
    layout->setContentsMargins(0, 0, 0, 4);
    layout->setSpacing(2);
    auto* t = new QLabel(title, w);
    t->setObjectName(QStringLiteral("pageTitle"));
    auto* s = new QLabel(subtitle, w);
    s->setObjectName(QStringLiteral("pageSubtitle"));
    s->setWordWrap(true);
    layout->addWidget(t);
    layout->addWidget(s);
    return w;
}

QLabel* makeSectionLabel(const QString& text, QWidget* parent)
{
    auto* l = new QLabel(text, parent);
    l->setObjectName(QStringLiteral("sectionTitle"));
    return l;
}

QLabel* makeMutedLabel(const QString& text, QWidget* parent)
{
    auto* l = new QLabel(text, parent);
    l->setObjectName(QStringLiteral("muted"));
    l->setWordWrap(true);
    return l;
}

void fillEducationCombo(QComboBox* combo)
{
    combo->clear();
    for (cm::Education e : cm::allEducationLevels())
        combo->addItem(toQ(cm::toString(e)), static_cast<int>(e));
}

void fillImportanceCombo(QComboBox* combo)
{
    combo->clear();
    for (cm::Importance i : {cm::Importance::Critical, cm::Importance::Important, cm::Importance::Optional})
        combo->addItem(toQ(cm::toString(i)), static_cast<int>(i));
}

void selectComboData(QComboBox* combo, int value)
{
    const int idx = combo->findData(value);
    if (idx >= 0)
        combo->setCurrentIndex(idx);
}

} // namespace ui
