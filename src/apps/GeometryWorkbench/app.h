#pragma once
#include "app_support.h"
#include "geometry/point_classification.h"
#include "geometry/polygons.h"

class PolygonCanvas : public QWidget {
  public:
    std::vector<QPointF> points;
    QPolygonF hull;
    QPointF query;
    bool ready = false, hasQuery = false, dragQuery = false;
    int dragged = -1, answer = -1;
    std::function<void(bool)> changed;
    std::function<void()> finish;

  protected:
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() != Qt::LeftButton)
            return;
        auto p = mousePosition(e);
        dragged = -1;
        dragQuery = false;
        // Первый клик после построения всегда задаёт P, даже прямо на вершине.
        if (ready && !hasQuery) {
            query = p;
            hasQuery = true;
            if (changed)
                changed(false);
            update();
            return;
        }
        if (hasQuery && QLineF(p, query).length() < 14) {
            dragQuery = true;
            return;
        }
        if (!(e->modifiers() & Qt::ShiftModifier))
            for (size_t i = 0; i < points.size(); ++i)
                if (QLineF(p, points[i]).length() < 12) {
                    dragged = int(i);
                    return;
                }
        if (!ready) {
            points.push_back(p);
            if (changed)
                changed(true);
        } else {
            query = p;
            hasQuery = true;
            if (changed)
                changed(false);
        }
        update();
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton && !ready) {
            if (finish)
                finish();
            e->accept();
            return;
        }
        QWidget::mouseDoubleClickEvent(e);
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (!(e->buttons() & Qt::LeftButton) || (!dragQuery && dragged < 0))
            return;
        auto p = mousePosition(e);
        p = {std::clamp(p.x(), 0., double(width())), std::clamp(p.y(), 0., double(height()))};
        if (dragQuery) {
            query = p;
            if (changed)
                changed(false);
        } else {
            points[size_t(dragged)] = p;
            if (changed)
                changed(true);
        }
        update();
    }
    void mouseReleaseEvent(QMouseEvent *) override {
        dragged = -1;
        dragQuery = false;
    }
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        canvasBackground(painter, rect());
        painter.setPen(QPen(QColor("#16a34a"), 2.5));
        painter.setBrush(QColor(22, 163, 74, 25));
        if (hull.size() >= 3)
            painter.drawPolygon(hull);
        else if (hull.size() == 2)
            painter.drawLine(hull[0], hull[1]);
        if (!ready && points.size() > 1) {
            QPolygonF input;
            for (auto p : points)
                input << p;
            painter.setPen(QPen(QColor("#94a3b8"), 1.5, Qt::DashLine));
            painter.setBrush(Qt::NoBrush);
            painter.drawPolyline(input);
        }
        for (size_t i = 0; i < points.size(); ++i) {
            painter.setPen(QColor("#1d4ed8"));
            painter.setBrush(QColor("#2563eb"));
            painter.drawEllipse(points[i], 5, 5);
            painter.setPen(QColor("#334155"));
            painter.drawText(points[i] + QPointF(8, -8), QString("V%1").arg(qulonglong(i + 1)));
        }
        if (hasQuery) {
            QColor color = answer == int(geometry::PointLocation::Inside)     ? QColor("#16a34a")
                           : answer == int(geometry::PointLocation::Outside)  ? QColor("#dc2626")
                           : answer == int(geometry::PointLocation::Boundary) ? QColor("#eab308")
                                                                              : QColor("#64748b");
            painter.setPen(QPen(color.darker(), 2));
            painter.setBrush(color);
            painter.drawEllipse(query, 8, 8);
            painter.setPen(QColor("#0f172a"));
            painter.drawText(query + QPointF(12, 18), "P");
        }
    }
};
class TaskWindow : public QMainWindow {
  public:
    PolygonCanvas *canvas = new PolygonCanvas;
    QCheckBox *online = new QCheckBox("Онлайн-пересчёт");
    QDoubleSpinBox *tolerance = new QDoubleSpinBox;
    QTextBrowser *result = new QTextBrowser;
    std::vector<geometry::Point> calculatedHull;
    TaskWindow() {
        QVBoxLayout *controls;
        setupWindow(*this, "Точка и выпуклый многоугольник", canvas, controls);
        auto *hint = new QLabel(
            "Клики — вершины. Двойной щелчок или кнопка строит оболочку. Следующий клик — P.\n\n"
            "Перетаскивайте P или вершины. Клик по свободному месту переносит P.");
        hint->setWordWrap(true);
        controls->addWidget(hint);
        auto *legend = new QLabel("Зелёный P — внутри\nКрасный P — снаружи\nЖёлтый P — на "
                                  "границе\nСерый P — нужен пересчёт");
        controls->addWidget(legend);
        online->setChecked(true);
        controls->addWidget(online);
        controls->addWidget(new QLabel("Допуск расстояния до границы, px"));
        tolerance->setRange(0, 5);
        tolerance->setDecimals(2);
        tolerance->setSingleStep(.1);
        tolerance->setValue(.5);
        controls->addWidget(tolerance);
        addButton(controls, "Построить / рассчитать", [this]() { calculate(); });
        addButton(controls, "Пример", [this]() { example(); });
        addButton(controls, "Очистить", [this]() { clear(); });
        result->setMinimumHeight(100);
        controls->addWidget(result, 1);
        canvas->finish = [this]() { calculate(); };
        canvas->changed = [this](bool verticesChanged) {
            if (!canvas->ready) {
                result->setPlainText(QString("Введено точек: %1.\nДвойной щелчок завершает ввод и "
                                             "строит выпуклую оболочку.")
                                         .arg(qulonglong(canvas->points.size())));
                canvas->update();
                return;
            }
            if (online->isChecked())
                calculate();
            else {
                canvas->answer = -1;
                if (verticesChanged) {
                    calculatedHull.clear();
                    canvas->hull.clear();
                }
                result->setPlainText("Данные изменены. Нажмите «Построить / рассчитать».");
                canvas->update();
            }
        };
        connect(online, &QCheckBox::toggled, this, [this](bool enabled) {
            if (enabled && canvas->ready)
                calculate();
        });
        connect(tolerance, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this]() {
            if (canvas->ready && canvas->changed)
                canvas->changed(false);
        });
        clear();
    }
    void clear() {
        canvas->points.clear();
        canvas->hull.clear();
        calculatedHull.clear();
        canvas->ready = false;
        canvas->hasQuery = false;
        canvas->dragged = -1;
        canvas->dragQuery = false;
        canvas->answer = -1;
        result->setPlainText(
            "Задайте минимум три неколлинеарные вершины кликами. Двойной щелчок строит оболочку.");
        canvas->update();
    }
    void calculate() {
        std::vector<geometry::Point> input;
        for (auto p : canvas->points)
            input.push_back(geometry_qt::toGeometryPoint(p));
        calculatedHull = geometry::convexHull(input);
        canvas->hull.clear();
        for (auto p : calculatedHull)
            canvas->hull << geometry_qt::toQPointF(p);
        if (!canvas->ready && calculatedHull.size() < 3) {
            result->setPlainText("Нужны минимум три разные точки, не лежащие на одной прямой. "
                                 "Продолжайте добавлять вершины.");
            canvas->answer = -1;
            canvas->update();
            return;
        }
        canvas->ready = true;
        if (!canvas->hasQuery) {
            result->setPlainText(
                QString("Оболочка построена. Вершин: %1.\nСледующий клик задаст точку P.")
                    .arg(qulonglong(calculatedHull.size())));
            canvas->update();
            return;
        }
        auto location = geometry::locateInConvexPolygon(
            calculatedHull, geometry_qt::toGeometryPoint(canvas->query), tolerance->value());
        canvas->answer = int(location);
        QString text = location == geometry::PointLocation::Inside ? "P внутри многоугольника."
                       : location == geometry::PointLocation::Outside
                           ? "P снаружи многоугольника."
                           : "P на границе с учётом допуска.";
        text += QString("\n\nВершин оболочки: %1\nДопуск: %2 px\nP: (%3; %4), экранные координаты.")
                    .arg(qulonglong(calculatedHull.size()))
                    .arg(tolerance->value(), 0, 'f', 2)
                    .arg(canvas->query.x(), 0, 'f', 2)
                    .arg(canvas->query.y(), 0, 'f', 2);
        if (calculatedHull.size() < 3)
            text += "\nОболочка вырождена в точку или отрезок: внутренней области нет.";
        result->setPlainText(text);
        canvas->update();
    }
    void example() {
        clear();
        canvas->points = {{100, 360}, {140, 100}, {360, 80}, {530, 210}, {420, 400}};
        calculate();
        canvas->query = {300, 230};
        canvas->hasQuery = true;
        calculate();
    }
    void smokeTest() {
        for (auto p : {QPointF(100, 100), QPointF(400, 100), QPointF(400, 350), QPointF(100, 350)})
            simulateClick(canvas, p);
        ensure(!canvas->ready, "vertices await completion");
        QMouseEvent twice(QEvent::MouseButtonDblClick, QPointF(100, 350), QPointF(100, 350),
                          QPointF(100, 350), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(canvas, &twice);
        ensure(canvas->ready && !canvas->hasQuery, "double click builds hull before P placement");
        simulateClick(canvas, {250, 200});
        ensure(canvas->answer == int(geometry::PointLocation::Inside),
               "next click places inside P");
        simulateDrag(canvas, {250, 200}, {500, 200});
        ensure(canvas->answer == int(geometry::PointLocation::Outside), "P outside while dragging");
        simulateDrag(canvas, {500, 200}, {400, 200});
        ensure(canvas->answer == int(geometry::PointLocation::Boundary),
               "P on edge while dragging");
        simulateDrag(canvas, {400, 200}, {400.3, 200});
        ensure(canvas->answer == int(geometry::PointLocation::Boundary),
               "boundary uses pixel distance tolerance");
        simulateDrag(canvas, {400.3, 200}, {400.8, 200});
        ensure(canvas->answer == int(geometry::PointLocation::Outside), "outside tolerance strip");
        tolerance->setValue(1);
        ensure(canvas->answer == int(geometry::PointLocation::Boundary),
               "tolerance control recalculates");
        online->setChecked(false);
        simulateDrag(canvas, {400.8, 200}, {500, 250});
        ensure(canvas->answer == -1, "stale point classification hidden");
        calculate();
        ensure(canvas->answer == int(geometry::PointLocation::Outside), "manual classification");
        online->setChecked(true);
        tolerance->setValue(.5);
        example();
    }
};
