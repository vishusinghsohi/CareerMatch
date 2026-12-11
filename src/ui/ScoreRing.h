#pragma once

#include <QWidget>

// Circular gauge that shows a compatibility percentage.
class ScoreRing : public QWidget {
    Q_OBJECT
public:
    explicit ScoreRing(QWidget* parent = nullptr);

    void setScore(double percent);
    double score() const { return m_score; }

    QSize sizeHint() const override { return {160, 160}; }
    QSize minimumSizeHint() const override { return {120, 120}; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    double m_score = 0.0;
};
