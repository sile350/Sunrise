#ifndef EXENGINE_H
#define EXENGINE_H

#include <QColor>
#include <QObject>
#include <QPixmap>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QVector>
#include <QWidget>

// Общие помощники упражнений (аналог pclassSel / sysImages / exn).
namespace ExAssets {
QString assetsDir();                         // .../assets
QString sysImage(const QString &name);       // .../assets/sysImages/name
QString exnPath(const QString &relative);    // .../assets/exn/relative
QString resourceImage(const QString &name);  // .../assets/resources/name
QPixmap pixmap(const QString &path);         // кэш
QStringList readLines(const QString &path);  // UTF-8, без пустых хвостов
QString readAll(const QString &path);
void playCorrect();
void playIncorrect();
void playMetronome(bool start, int bpm);
}

// Спрайт сцены пациента (1920x1080). Карта pclassSel из оригинала.
struct ExSprite {
    QString name;
    QString name2; // второй ключ оригинала (pclassSel.name2): метка клетки, часть тела
    QString word;
    QString path;
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    QColor color = Qt::black;
    bool movable = false;
    bool visible = true;
    bool border = false;       // выбор пациента — рамка (видна на обоих экранах)
    QColor borderColor = QColor(0, 102, 255); // цвет рамки выбора (по умолчанию синий; 7.1.3 — зелёный)
    bool dborder = false;      // подсказка врача — видна только врачу
    QColor dborderColor = QColor(255, 140, 0); // цвет пунктирной рамки врача (по умолчанию оранжевый)
    bool green = false;
    bool red = false;
    bool doctorOnly = false;   // видно только врачу (otv, hint)
    bool patientOnly = false;
    bool isText = false;
    int patientY = -1;         // если >= 0 — Y на экране пациента (врач по-прежнему использует y)
    QColor tint = QColor(0, 0, 0, 0); // заливка поверх картинки (selectColorable), alpha 0 — нет
    qreal opacity = 1.0;       // 6.1.2: полупрозрачная «дорисовка» (setOpacity alpha=100/255)
  qreal angle = 0;         // 7.1.8: угол стрелок (градусы)
    int pivotX = -1;           // центр вращения (сцена); -1 — центр спрайта
    int pivotY = -1;
    QPixmap pix;
    QPixmap doctorPix;         // если задана — врач видит её вместо pix (у пациента в оригинале своя картинка)

    int viewY(bool patientView) const { return (patientView && patientY >= 0) ? patientY : y; }
    QRect rect() const { return QRect(x, y, w, h); }
    QRect rectFor(bool patientView) const { return QRect(x, viewY(patientView), w, h); }
    bool hit(int px, int py) const {
        return visible && px > x && px < x + w && py > y && py < y + h;
    }
    bool hit(int px, int py, bool patientView) const {
        const int yy = viewY(patientView);
        return visible && px > x && px < x + w && py > yy && py < yy + h;
    }
    void setImage(const QString &file, int scalePercent = 100);
    void setText(const QString &text, int fontSize = 26, const QColor &c = Qt::black, int scalePercent = 100,
                 bool italic = false, int extraPadX = 0, bool bold = false);
    // Многострочная метка с рамкой (Label BorderStyle=FixedSingle, AutoSize=false).
    void setBox(const QString &text, int width, int height, int pointSize, bool bordered = true, bool bold = false,
                bool italic = false);
    void setCenterX(int totalWidth) { x = (totalWidth - w) / 2; }
};

class ExEngine : public QObject {
    Q_OBJECT
public:
    explicit ExEngine(QObject *parent = nullptr) : QObject(parent) {}

    QVector<ExSprite> sprites;
    bool block = false;
    QColor background = QColor(249, 249, 249);
    QSize sceneSize = QSize(1920, 1080);

    int addSprite();
    ExSprite &last() { return sprites.last(); }
    int indexByName(const QString &name) const;
    int indexByName2(const QString &name2) const;
    int topAt(const QPoint &p, bool patientView) const;
    void clear() { sprites.clear(); m_moving = -1; }

    // Ввод пациента (координаты сцены).
    virtual void patientPress(const QPoint &p);
    virtual void patientMove(const QPoint &p);
    virtual void patientRelease(const QPoint &p);
    // Клик врача по зеркалу (координаты сцены). Правая кнопка — doctorClick(p, button).
    virtual void doctorClick(const QPoint &p);
    virtual void doctorClick(const QPoint &p, Qt::MouseButton button);

    // Результат кнопки done: спрайт done превращается в correct/incorrect.
    void finishDone(bool wrong);
    void addDoneButton(int x, int y);
    void clearMarks();

signals:
    void changed();
    void resultRecorded(bool wrong);

protected:
    int m_moving = -1;
    QPoint m_off;
    QPoint m_start;
    bool m_dragging = false;
};

// Виджет отрисовки сцены движка: врач (зеркало) или пациент.
class ExCanvas : public QWidget {
    Q_OBJECT
public:
    explicit ExCanvas(bool patient, QWidget *parent = nullptr);
    void setEngine(ExEngine *engine);
    ExEngine *engine() const { return m_engine; }
    void setPatient(bool p) { m_patient = p; update(); }
    QPointF toScene(const QPoint &p) const;

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;

private:
    double scaleFactor() const;
    QPointF originOffset() const;
    ExEngine *m_engine = nullptr;
    bool m_patient = false;
};

#endif
