#include "ui/ScoreRing.h"

#include <QPainter>

#include <algorithm>
#include <cmath>

ScoreRing::ScoreRing(QWidget* parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setFixedSize(sizeHint());
}

void ScoreRing::setScore(double percent)
{
    m_score = std::clamp(percent, 0.0, 100.0);
    setAccessibleName(QStringLiteral("Compatibility %1 percent").arg(std::lround(m_score)));
    update();
}

void ScoreRing::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const int side = std::min(width(), height());
    const qreal pen = side * 0.06;
    const QRectF ring(pen / 2 + (width() - side) / 2.0, pen / 2 + (height() - side) / 2.0,
                      side - pen, side - pen);

    // Neutral track + single accent colour: the number carries the meaning.
    p.setPen(QPen(QColor(0xe5, 0xe7, 0xeb), pen, Qt::SolidLine, Qt::FlatCap));
    p.drawEllipse(ring);

    if (m_score > 0.0) {
        p.setPen(QPen(QColor(0x25, 0x63, 0xeb), pen, Qt::SolidLine, Qt::FlatCap));
        p.drawArc(ring, 90 * 16, -static_cast<int>(std::lround(m_score / 100.0 * 360.0 * 16.0)));
    }

    QFont big = font();
    big.setPixelSize(static_cast<int>(side * 0.20));
    big.setWeight(QFont::DemiBold);
    p.setFont(big);
    p.setPen(QColor(0x11, 0x18, 0x27));
    const QRectF upper(0, 0, width(), height() * 0.56);
    p.drawText(upper, Qt::AlignHCenter | Qt::AlignBottom,
               QStringLiteral("%1%").arg(m_score, 0, 'f', 1));

    QFont small = font();
    small.setPixelSize(static_cast<int>(side * 0.075));
    small.setLetterSpacing(QFont::AbsoluteSpacing, 0.6);
    p.setFont(small);
    p.setPen(QColor(0x6b, 0x72, 0x80));
    p.drawText(QRectF(0, height() * 0.59, width(), height() * 0.2),
               Qt::AlignHCenter | Qt::AlignTop, tr("COMPATIBILITY"));
}
