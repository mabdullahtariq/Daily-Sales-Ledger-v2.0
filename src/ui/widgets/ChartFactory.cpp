#include "ui/widgets/ChartFactory.h"

#include <QAreaSeries>
#include <QBarCategoryAxis>
#include <QBarSeries>
#include <QBarSet>
#include <QCategoryAxis>
#include <QChart>
#include <QChartView>
#include <QDateTimeAxis>
#include <QGraphicsLayout>
#include <QHorizontalBarSeries>
#include <QLegend>
#include <QLegendMarker>
#include <QLineSeries>
#include <QLinearGradient>
#include <QPieSeries>
#include <QPieSlice>
#include <QtMath>

#include "ui/Format.h"
#include "ui/Theme.h"

namespace ChartFactory {

namespace {

bool g_animations = true;

double rupees(Cents cents)
{
    return static_cast<double>(cents) / 100.0;
}

// A dark, borderless chart with no margins
QChart* newChart()
{
    auto* chart = new QChart;
    chart->setBackgroundVisible(false);
    chart->setPlotAreaBackgroundVisible(false);
    chart->setBackgroundRoundness(0);
    chart->setMargins(QMargins(0, 4, 4, 0));
    chart->layout()->setContentsMargins(0, 0, 0, 0);
    chart->legend()->setVisible(false);
    chart->setAnimationOptions(g_animations ? QChart::SeriesAnimations : QChart::NoAnimation);
    chart->setAnimationDuration(450);
    return chart;
}

QFont smallFont()
{
    QFont font;
    font.setFamilies({"Segoe UI Variable Text", "Segoe UI", "Inter", "DejaVu Sans"});
    font.setPointSizeF(8.5);
    return font;
}

void styleAxis(QAbstractAxis* axis, bool showGrid)
{
    axis->setLabelsColor(Theme::kMuted);
    axis->setLabelsFont(smallFont());
    axis->setLineVisible(false);
    axis->setGridLineVisible(showGrid);
    axis->setGridLineColor(Theme::kGrid);
    axis->setMinorGridLineVisible(false);
    axis->setTitleVisible(false);
}

// A "nice" step for an axis: 1, 2, 2.5 or 5 times a power of ten,
// so the labels read 0, 50K, 100K ... instead of 0, 47312, 94624 ...
double niceStep(double maxValue, int ticks)
{
    if (maxValue <= 0) return 1;
    const double raw = maxValue / ticks;
    const double magnitude = std::pow(10.0, std::floor(std::log10(raw)));
    const double normalized = raw / magnitude;
    double nice = 10;
    if (normalized <= 1) nice = 1;
    else if (normalized <= 2) nice = 2;
    else if (normalized <= 2.5) nice = 2.5;
    else if (normalized <= 5) nice = 5;
    return nice * magnitude;
}

// 125000 -> "125K", 1500000 -> "1.5M", 750 -> "750"
QString shortNumber(double value)
{
    auto trimmed = [](double v, const char* suffix) {
        QString text = QString::number(v, 'f', 1);
        if (text.endsWith(".0")) text.chop(2);
        return text + suffix;
    };
    if (value >= 1e9) return trimmed(value / 1e9, "B");
    if (value >= 1e6) return trimmed(value / 1e6, "M");
    if (value >= 1e3) return trimmed(value / 1e3, "K");
    QString text = QString::number(value, 'f', value < 10 && value != std::floor(value) ? 1 : 0);
    return text;
}

// A value axis from 0 with short, rounded labels
QCategoryAxis* niceValueAxis(double maxValue)
{
    const double step = niceStep(maxValue > 0 ? maxValue : 1, 4);
    const double top = step * std::max(1.0, std::ceil((maxValue > 0 ? maxValue : 1) / step));
    auto* axis = new QCategoryAxis;
    axis->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
    axis->setStartValue(0);
    for (double v = step; v <= top + step / 2; v += step) axis->append(shortNumber(v), v);
    axis->setRange(0, top);
    styleAxis(axis, true);
    return axis;
}

QString shortenName(const QString& name, int maxLength = 22)
{
    return name.length() > maxLength ? name.left(maxLength - 1) + QChar(0x2026) : name;
}

} // namespace

void setAnimationsEnabled(bool enabled)
{
    g_animations = enabled;
}

QChartView* createView(QWidget* parent)
{
    auto* view = new QChartView(parent);
    view->setRenderHint(QPainter::Antialiasing);
    view->setFrameShape(QFrame::NoFrame);
    view->setStyleSheet("background: transparent;");
    view->setBackgroundBrush(Qt::NoBrush);
    view->setChart(newChart());
    return view;
}

void setChart(QChartView* view, QChart* chart)
{
    QChart* old = view->chart();
    view->setChart(chart);   // the view does not delete the previous chart itself
    delete old;
}

QChart* emptyMessage(const QString& message)
{
    QChart* chart = newChart();
    chart->setTitle(message);
    chart->setTitleBrush(Theme::kFaint);
    QFont font = smallFont();
    font.setPointSizeF(10);
    chart->setTitleFont(font);
    return chart;
}

QChart* revenueTrend(const std::vector<RevenuePoint>& points, TrendGrouping grouping)
{
    if (points.empty()) return emptyMessage("No sales in this period");

    QChart* chart = newChart();
    double maxRevenue = 0;
    for (const RevenuePoint& p : points) maxRevenue = std::max(maxRevenue, rupees(p.revenueCents));

    if (grouping == TrendGrouping::Monthly) {
        // One column per month
        auto* set = new QBarSet("Revenue");
        set->setColor(Theme::kAccent);
        set->setBorderColor(Theme::kAccent);
        QStringList categories;
        for (const RevenuePoint& p : points) {
            *set << rupees(p.revenueCents);
            categories << Format::displayMonth(p.period).replace(" 20", " '");
        }
        auto* series = new QBarSeries;
        series->append(set);
        series->setBarWidth(points.size() < 4 ? 0.35 : 0.6);
        chart->addSeries(series);

        auto* xAxis = new QBarCategoryAxis;
        xAxis->append(categories);
        styleAxis(xAxis, false);
        chart->addAxis(xAxis, Qt::AlignBottom);
        series->attachAxis(xAxis);
        QCategoryAxis* yAxis = niceValueAxis(maxRevenue);
        chart->addAxis(yAxis, Qt::AlignLeft);
        series->attachAxis(yAxis);
        return chart;
    }

    // Daily: a line with a soft gradient below it
    auto* upper = new QLineSeries;
    auto* lower = new QLineSeries;
    for (const RevenuePoint& p : points) {
        const qreal x = static_cast<qreal>(Format::toQDate(p.period).startOfDay().toMSecsSinceEpoch());
        upper->append(x, rupees(p.revenueCents));
        lower->append(x, 0);
    }
    auto* area = new QAreaSeries(upper, lower);
    QLinearGradient gradient(QPointF(0, 0), QPointF(0, 1));
    gradient.setCoordinateMode(QGradient::ObjectBoundingMode);
    QColor top = Theme::kAccent;
    top.setAlpha(120);
    QColor bottom = Theme::kAccent;
    bottom.setAlpha(0);
    gradient.setColorAt(0.0, top);
    gradient.setColorAt(1.0, bottom);
    area->setBrush(gradient);
    area->setPen(QPen(Theme::kAccent, 2.2));
    chart->addSeries(area);

    auto* xAxis = new QDateTimeAxis;
    xAxis->setFormat(points.size() > 120 ? "MMM yy" : "dd MMM");
    xAxis->setTickCount(std::min<int>(7, std::max<int>(2, static_cast<int>(points.size()))));
    styleAxis(xAxis, false);
    chart->addAxis(xAxis, Qt::AlignBottom);
    area->attachAxis(xAxis);
    if (points.size() == 1) {   // a single day: widen the axis so the point is visible
        const qreal x = upper->at(0).x();
        xAxis->setRange(QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(x) - 86400000),
                        QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(x) + 86400000));
    }

    QCategoryAxis* yAxis = niceValueAxis(maxRevenue);
    chart->addAxis(yAxis, Qt::AlignLeft);
    area->attachAxis(yAxis);
    return chart;
}

QChart* paymentDonut(const PaymentBreakdown& breakdown)
{
    QChart* chart = newChart();
    chart->setMargins(QMargins(0, 0, 0, 0));
    auto* series = new QPieSeries;
    series->setHoleSize(0.64);
    series->setPieSize(0.94);

    if (breakdown.totalRevenueCents <= 0) {
        QPieSlice* slice = series->append("No revenue", 1);
        slice->setColor(QColor("#1E2A42"));
        slice->setBorderColor(Theme::kCard);
    } else {
        for (const MethodTotal& m : breakdown.methods) {
            if (m.revenueCents <= 0) continue;
            QPieSlice* slice = series->append(Format::qs(paymentMethodToString(m.method)), rupees(m.revenueCents));
            slice->setColor(Theme::paymentColor(m.method));
            slice->setBorderColor(Theme::kCard);
            slice->setBorderWidth(3);
        }
    }
    chart->addSeries(series);
    return chart;
}

QChart* paymentColumns(const PaymentBreakdown& breakdown)
{
    if (breakdown.totalRevenueCents <= 0) return emptyMessage("No revenue in this period");

    QChart* chart = newChart();
    auto* series = new QBarSeries;
    double maxRevenue = 0;
    for (const MethodTotal& m : breakdown.methods) {
        auto* set = new QBarSet(Format::qs(paymentMethodToString(m.method)));
        *set << rupees(m.revenueCents);
        set->setColor(Theme::paymentColor(m.method));
        set->setBorderColor(Theme::paymentColor(m.method));
        set->setLabelColor(Theme::kText);
        series->append(set);
        maxRevenue = std::max(maxRevenue, rupees(m.revenueCents));
    }
    series->setBarWidth(0.7);
    chart->addSeries(series);

    auto* xAxis = new QBarCategoryAxis;
    xAxis->append(QStringList{" "});
    styleAxis(xAxis, false);
    xAxis->setLabelsVisible(false);
    chart->addAxis(xAxis, Qt::AlignBottom);
    series->attachAxis(xAxis);
    QCategoryAxis* yAxis = niceValueAxis(maxRevenue);
    chart->addAxis(yAxis, Qt::AlignLeft);
    series->attachAxis(yAxis);

    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->legend()->setLabelColor(Theme::kMuted);
    chart->legend()->setFont(smallFont());
    return chart;
}

QChart* topItems(const std::vector<ItemTotal>& items, bool byRevenue, int maxItems)
{
    if (items.empty()) return emptyMessage("No items sold in this period");

    QChart* chart = newChart();
    chart->setMargins(QMargins(0, 4, 22, 0));   // room for the last axis label
    const int count = std::min<int>(maxItems, static_cast<int>(items.size()));
    auto* set = new QBarSet(byRevenue ? "Revenue" : "Units sold");
    const QColor color = byRevenue ? Theme::kTeal : Theme::kAccent;
    set->setColor(color);
    set->setBorderColor(color);

    // Horizontal bars are drawn bottom-up, so add the items in reverse
    // to put the best seller at the top.
    QStringList names;
    double maxValue = 0;
    for (int i = count - 1; i >= 0; --i) {
        const ItemTotal& item = items[static_cast<std::size_t>(i)];
        const double value = byRevenue ? rupees(item.revenueCents) : static_cast<double>(item.quantity);
        *set << value;
        names << shortenName(Format::qs(item.name));
        maxValue = std::max(maxValue, value);
    }
    auto* series = new QHorizontalBarSeries;
    series->append(set);
    series->setBarWidth(0.62);
    chart->addSeries(series);

    auto* yAxis = new QBarCategoryAxis;
    yAxis->append(names);
    styleAxis(yAxis, false);
    yAxis->setLabelsColor(Theme::kText);
    chart->addAxis(yAxis, Qt::AlignLeft);
    series->attachAxis(yAxis);
    QCategoryAxis* xAxis = niceValueAxis(maxValue);
    chart->addAxis(xAxis, Qt::AlignBottom);
    series->attachAxis(xAxis);
    return chart;
}

} // namespace ChartFactory
