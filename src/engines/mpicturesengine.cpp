#include "mpicturesengine.h"

#include <QDir>
#include <QFileInfo>
#include <QRandomGenerator>
#include <QSet>
#include <QTimer>

#include <algorithm>
#include <cmath>

MPicturesEngine::MPicturesEngine(QObject *parent) : ExEngine(parent) {
    m_clockTimer.setInterval(40);
    connect(&m_clockTimer, &QTimer::timeout, this, [this]() { stepClockHand(m_clockStepRight); });
}

namespace {

QVector<int> shuffled(QVector<int> v) {
    for (int i = v.size() - 1; i > 0; --i) {
        const int j = int(QRandomGenerator::global()->bounded(i + 1));
        std::swap(v[i], v[j]);
    }
    return v;
}

const char *kDoneName = "done";

// mpictures.pictureBox1.Location = (48, 14) внутри UserControl, который uprSpace
// ставит в Left/Top (см. uprSpace.initEx). Координаты спрайтов в оригинале — внутри pictureBox.
constexpr int kBoxX = 48;
constexpr int kBoxY = 14;

// Пересчёт координат докторской панели в координаты пациента: Convert.ToInt16(v) * 100 / scale.
inline int pc(int v, int scale = 70) { return v * 100 / scale; }

} // namespace

int MPicturesEngine::storyCount(const QString &folder) {
    int n = 0;
    while (QFileInfo::exists(ExAssets::exnPath(folder + QStringLiteral("/") + QString::number(n + 1) + QStringLiteral(".png")))) {
        ++n;
    }
    return n;
}

void MPicturesEngine::setHintVisible(bool on) {
    m_hintVisible = on;
    const int i = indexByName(QStringLiteral("rcolors"));
    if (i >= 0) {
        sprites[i].visible = on;
        emit changed();
    }
}

void MPicturesEngine::resetDoneState() {
    block = false;
    m_moving = -1;
    m_dragging = false;
}

void MPicturesEngine::rebuild(bool newPicks) {
    clear();
    resetDoneState();
    m_assign.clear();
    m_home.clear();
    m_ans112.clear();
    m_seriesDone = false;
    m_hint.clear();
    background = QColor(249, 249, 249);
    if (newPicks) {
        dSay.clear();
    }
    if (runtime == QLatin1String("1.1.2")) {
        if (newPicks) {
            m_pics.clear();
        }
        build112();
    } else if (runtime == QLatin1String("1.1.4")) {
        build114();
    } else if (runtime == QLatin1String("1.2.1")) {
        build121();
    } else if (runtime == QLatin1String("1.2.3")) {
        build123();
    } else if (runtime == QLatin1String("2.2.1")) {
        build221();
    } else if (runtime == QLatin1String("7.1.3")) {
        if (newPicks) {
            m_pairSel = -1;
        }
        build713();
    } else if (runtime == QLatin1String("7.1.4")) {
        if (newPicks) {
            m_pairSel = -1;
        }
        build714();
    } else if (runtime == QLatin1String("7.1.5")) {
        if (newPicks) {
            m_mathInput.clear();
            m_mathAnswer.clear();
            m_mathExpr.clear();
            m_hint.clear();
        }
        build715();
    } else if (runtime == QLatin1String("7.1.7")) {
        build717();
    } else if (runtime == QLatin1String("7.1.8")) {
        if (newPicks) {
            m_clockHand = QStringLiteral("min");
        }
        build718();
    } else if (runtime == QLatin1String("7.1.9")) {
        build719();
    }
    m_assign = QVector<int>(sprites.size(), -1);
    emit changed();
}

// ---------------- 1.1.2 / 1.1.3 ----------------
//
// Раскладка пациента = координаты докторской панели (mpictures d1.1.2) * 100 / 70,
// плюс смещение pictureBox (48, 14). Картинки 350x210, подписи (fN.png) 350x40.

void MPicturesEngine::build112() {
    const bool show = p1 != QLatin1String("2");
    const int level = qBound(1, p2.toInt(), 3);
    const int n = level + 1;
    const QString dir = folder + QLatin1Char('/');
    // doctorInit: rnd.Next(1, 30) без повторов -> номера только 1..29
    if (m_pics.size() != n) {
        const int total = qMin(29, qMax(n, storyCount(folder)));
        QVector<int> all;
        for (int i = 1; i <= total; ++i) {
            all.append(i);
        }
        all = shuffled(all);
        m_pics = all.mid(0, n);
    }

    // doctor x, y сюжетов и y подписей (уровни 1..3), режим 1 («показать»)
    static const int m1x[3] = {227, 127, 227};
    static const int m1y[3][4] = {{81, 381, 0, 0}, {10, 215, 420, 0}, {0, 180, 360, 540}};
    static const int m1c[3][4] = {{231, 531, 0, 0}, {157, 362, 567, 0}, {150, 330, 510, 690}};
    // режим 2 («подписать»): картинки слева, подписи-кандидаты справа (x = 490)
    static const int m2y[3][4] = {{81, 281, 0, 0}, {10, 215, 420, 0}, {10, 190, 370, 550}};
    static const int m2cy[3][4] = {{181, 381, 0, 0}, {100, 291, 491, 0}, {100, 261, 431, 641}};

    // подпись над экраном: label2 в uprSpace (750,10), Arial 20 Italic.
    // Спрайт есть всегда, чтобы индексы картинок (dSay) не менялись при переключении режима.
    {
        QString label;
        if (folder == QLatin1String("1.1.3")) {
            // 7.1: без подписей — «ПОКАЖИ…»; с подписями — «Подпишите…».
            label = show ? QStringLiteral("Покажи предметные картинки")
                         : QStringLiteral("Подпишите предметные картинки");
        } else {
            label = show ? QStringLiteral("Покажите сюжетные картинки")
                         : QStringLiteral("Подпишите сюжетные картинки");
        }
        const int li = addSprite();
        sprites[li].setText(label.isEmpty() ? QStringLiteral(" ") : label, 20, Qt::black, 100, true);
        sprites[li].x = 750;
        sprites[li].y = 10;
        sprites[li].name = QStringLiteral("label");
        sprites[li].visible = !label.isEmpty();
    }

    for (int k = 0; k < n; ++k) {
        const int num = m_pics[k];
        const int docX = show ? m1x[level - 1] : 127;
        const int docY = show ? m1y[level - 1][k] : m2y[level - 1][k];
        const int capDocY = show ? m1c[level - 1][k] : docY + 147;
        int i = addSprite();
        sprites[i].setImage(ExAssets::exnPath(dir + QString::number(num) + QStringLiteral(".png")));
        sprites[i].x = kBoxX + pc(docX);
        sprites[i].y = kBoxY + pc(docY);
        sprites[i].name = QStringLiteral("pic");
        sprites[i].word = QString::number(num);
        i = addSprite();
        if (show) {
            sprites[i].setImage(ExAssets::exnPath(dir + QStringLiteral("f") + QString::number(num) + QStringLiteral(".png")));
            sprites[i].name = QStringLiteral("capshow");
        } else {
            sprites[i].setImage(ExAssets::exnPath(QStringLiteral("1.1.2/void.png")));
            sprites[i].name = QStringLiteral("slot");
            sprites[i].patientOnly = true;
        }
        sprites[i].x = kBoxX + pc(docX);
        sprites[i].y = kBoxY + pc(capDocY);
    }
    if (!show) {
        // У врача под картинками остаются правильные подписи (d1.1.2: fN.png, name "no"), у пациента — void.png.
        for (int k = 0; k < n; ++k) {
            const int i = addSprite();
            sprites[i].setImage(ExAssets::exnPath(dir + QStringLiteral("f") + QString::number(m_pics[k]) + QStringLiteral(".png")));
            sprites[i].x = kBoxX + pc(127);
            sprites[i].y = kBoxY + pc(m2y[level - 1][k] + 147);
            sprites[i].name = QStringLiteral("no");
            sprites[i].doctorOnly = true;
        }
    }
    if (!show) {
        const QVector<int> order = shuffled(m_pics);
        for (int k = 0; k < order.size(); ++k) {
            const int i = addSprite();
            sprites[i].setImage(ExAssets::exnPath(dir + QStringLiteral("f") + QString::number(order[k]) + QStringLiteral(".png")));
            sprites[i].x = kBoxX + pc(490);
            sprites[i].y = kBoxY + pc(m2cy[level - 1][k]);
            sprites[i].name = QStringLiteral("cap");
            sprites[i].word = QString::number(order[k]);
            sprites[i].movable = true;
        }
    }
    // кнопка «готово» (sysImages\done.png) в оригинале в (1500, 600)
    addDoneButton(kBoxX + 1500, kBoxY + 600);
    restoreDoctorHighlights();
    m_home.resize(sprites.size());
    for (int i = 0; i < sprites.size(); ++i) {
        m_home[i] = QPoint(sprites[i].x, sprites[i].y);
    }
}

QRect MPicturesEngine::captionDropZone(int picIndex) const {
    if (picIndex < 0 || picIndex >= sprites.size()) {
        return {};
    }
    QRect zone = sprites[picIndex].rect();
    // Слот подписи сразу под картинкой (capshow / slot).
    const int slot = picIndex + 1;
    if (slot < sprites.size()
        && (sprites[slot].name == QLatin1String("slot") || sprites[slot].name == QLatin1String("capshow"))) {
        zone = zone.united(sprites[slot].rect());
    } else {
        // Запас: полоса под картинкой той же ширины (подпись ~40 doc → ~57 patient).
        zone.setHeight(zone.height() + qMax(50, sprites[picIndex].h / 4));
    }
    // Небольшой запас по краям, чтобы отпускание «рядом» тоже срабатывало.
    return zone.adjusted(-12, -8, 12, 20);
}

void MPicturesEngine::setMatchingCaptionHighlight(const QString &word, bool on) {
    if (word.isEmpty()) {
        return;
    }
    for (ExSprite &sp : sprites) {
        if (sp.name == QLatin1String("cap") && sp.word == word) {
            sp.dborder = on;
        }
    }
}

void MPicturesEngine::restoreDoctorHighlights() {
    for (ExSprite &sp : sprites) {
        if (sp.name == QLatin1String("pic") || sp.name == QLatin1String("cap")) {
            sp.dborder = false;
        }
    }
    for (const QString &s : dSay) {
        const int idx = s.toInt();
        if (idx < 0 || idx >= sprites.size() || sprites[idx].name != QLatin1String("pic")) {
            continue;
        }
        sprites[idx].dborder = true;
        setMatchingCaptionHighlight(sprites[idx].word, true);
    }
}

bool MPicturesEngine::captionAtSlot(int capIndex, int picIndex) const {
    if (capIndex < 0 || capIndex >= sprites.size() || picIndex < 0 || picIndex >= sprites.size()) {
        return false;
    }
    // После snap подпись стоит в (pic.x, pic.y + pic.h); допуск на дробный масштаб.
    const int ex = sprites[picIndex].x;
    const int ey = sprites[picIndex].y + sprites[picIndex].h;
    return qAbs(sprites[capIndex].x - ex) <= 8 && qAbs(sprites[capIndex].y - ey) <= 8;
}

void MPicturesEngine::pressDone112() {
    const bool show = p1 != QLatin1String("2");
    const int n = m_pics.size();
    const int off = label112Offset();

    if (show) {
        // 5.2 / 7.3: все выделенные пациентом картинки, а не только первая.
        QVector<int> selected;
        for (int k = 0; k < n; ++k) {
            const int pi = 2 * k + off;
            if (sprites[pi].border) {
                selected.append(pi);
            }
        }
        if (selected.isEmpty()) {
            return;
        }

        QSet<int> targets;
        for (const QString &s : dSay) {
            bool ok = false;
            const int idx = s.toInt(&ok);
            if (ok && idx >= 0 && idx < sprites.size() && sprites[idx].name == QLatin1String("pic")) {
                targets.insert(idx);
            }
        }

        bool allOk = !targets.isEmpty() && selected.size() == targets.size();
        if (allOk) {
            for (int pi : selected) {
                if (!targets.contains(pi)) {
                    allOk = false;
                    break;
                }
            }
        }

        if (allOk) {
            for (int pi : selected) {
                sprites[pi].border = false;
                sprites[pi].dborder = false;
                sprites[pi].green = true;
                sprites[pi].red = false;
            }
            finishDone(false);
            return;
        }

        // Частично / с ошибкой: верные — зелёные без выделения; неверные — красные;
        // заданные врачом, но не найденные — dborder остаётся.
        for (int pi : selected) {
            sprites[pi].border = false;
            if (targets.contains(pi)) {
                sprites[pi].green = true;
                sprites[pi].red = false;
                sprites[pi].dborder = false;
            } else {
                sprites[pi].red = true;
                sprites[pi].green = false;
            }
        }
        finishDone(true);
        return;
    }

    // Режим «подписать» (5.4–5.5 / 7.5–7.6): оценка по фактическому положению подписей.
    struct Place {
        int cap = -1;
        int pic = -1;
        bool ok = false;
    };
    QVector<Place> places;
    QSet<int> coveredTargets;

    for (int ci = 0; ci < sprites.size(); ++ci) {
        if (sprites[ci].name != QLatin1String("cap")) {
            continue;
        }
        for (int k = 0; k < n; ++k) {
            const int pi = 2 * k + off;
            if (!captionAtSlot(ci, pi)) {
                continue;
            }
            Place pl;
            pl.cap = ci;
            pl.pic = pi;
            pl.ok = sprites[pi].word == sprites[ci].word && dSay.contains(QString::number(pi));
            places.append(pl);
            if (pl.ok) {
                coveredTargets.insert(pi);
            }
            break;
        }
    }
    if (places.isEmpty()) {
        return;
    }

    QSet<int> targets;
    for (const QString &s : dSay) {
        bool ok = false;
        const int idx = s.toInt(&ok);
        if (ok && idx >= 0 && idx < sprites.size() && sprites[idx].name == QLatin1String("pic")) {
            targets.insert(idx);
        }
    }

    bool wrong = false;
    for (int t : targets) {
        if (!coveredTargets.contains(t)) {
            wrong = true;
            break;
        }
    }

    for (const Place &pl : places) {
        if (pl.ok) {
            sprites[pl.cap].green = true;
            sprites[pl.cap].red = false;
            sprites[pl.cap].dborder = false;
            sprites[pl.pic].dborder = false;
        } else {
            // Верная подпись под неверной картинкой / лишняя — красным на обоих экранах.
            sprites[pl.cap].red = true;
            sprites[pl.cap].green = false;
            wrong = true;
        }
    }

    // Не размещённые по заданию цели врача: dborder у картинки и подходящей подписи сохраняем.
    for (int t : targets) {
        if (!coveredTargets.contains(t)) {
            sprites[t].dborder = true;
            setMatchingCaptionHighlight(sprites[t].word, true);
        }
    }

    m_ans112.clear();
    for (const Place &pl : places) {
        m_ans112.append(qMakePair(pl.pic, pl.ok));
    }
    finishDone(wrong);
}

int MPicturesEngine::label112Offset() const {
    // подпись «label» занимает первый спрайт (если есть)
    return (!sprites.isEmpty() && sprites[0].name == QLatin1String("label")) ? 1 : 0;
}

// ---------------- 1.1.4 ----------------

void MPicturesEngine::build114() {
    const QString dir = QStringLiteral("1.1.4/");
    const int q = qBound(1, currentEx, 6);
    static const char *hints[] = {
        "Спать хотите? (да? (киваем); нет? (качаем головой); просим выбрать картинку с кроватью)",
        "Пить хотите? (да? (киваем); нет? (качаем головой); даем ему стакан с водой и/или просим показать стакан с водой на картинке)",
        "Есть хотите? (да? (киваем); нет? (качаем головой); предлагаем ему что-нибудь съедобное и/или просим выбрать картинку с едой).",
        "За окном день или ночь? (просим выбрать нужную картинку)",
        "За окном дождь, снег или солнце? (просим выбрать нужную картинку)",
        "Сейчас зима, весна, лето или осень? (просим выбрать нужную картинку)"};
    m_hint = QString::fromUtf8(hints[q - 1]);

    if (p1 == QLatin1String("2")) {
        // uprSpace.showQuestion: Arial 28, Top = Height / 2
        if (!questionText.trimmed().isEmpty()) {
            const int i = addSprite();
            sprites[i].setText(questionText.trimmed(), 28);
            sprites[i].setCenterX(1920);
            sprites[i].y = 540;
            sprites[i].name = QStringLiteral("question");
        }
        return;
    }
    // uprSpace.ShowText114: Arial 24, Top = 11, по центру
    {
        const QStringList texts = {QStringLiteral("Спать хотите? "), QStringLiteral("Пить хотите? "),
                                   QStringLiteral(" Есть хотите? "), QStringLiteral("  За окном день или ночь?  "),
                                   QStringLiteral("  За окном дождь, снег или солнце? "),
                                   QStringLiteral("  Сейчас зима, весна, лето или осень?  ")};
        const int i = addSprite();
        sprites[i].setText(texts[q - 1].trimmed(), 24);
        sprites[i].setCenterX(1920);
        sprites[i].y = 11;
        sprites[i].name = QStringLiteral("question");
    }
    // Картинки: doctor (x,y) * 100 / 70, y - 50; uprSpace: Left = 400, Top = 50 (+ pictureBox 48,14).
    const int ox = 400 + kBoxX;
    const int oy = 50 + kBoxY;
    struct Item {
        const char *file;
        int dx;
        int dy;
    };
    QVector<Item> items;
    switch (q) {
    case 1: items = {{"11.png", 227, 81}, {"12.png", 227, 320 + 81}}; break;
    case 2:
    case 3: items = {{"21.png", 227, 81}, {"22.png", 227, 320 + 81}}; break;
    case 4: items = {{"41.png", 227, 81}, {"42.png", 227, 320 + 81}}; break;
    case 5: items = {{"51.png", 5, 81}, {"52.png", 5 + 480, 81}, {"53.png", 5, 320 + 81}}; break;
    default: items = {{"61.png", 5, 81}, {"62.png", 5 + 480, 81}, {"63.png", 5, 320 + 81}, {"64.png", 5 + 480, 320 + 81}}; break;
    }
    for (const Item &it : items) {
        const int i = addSprite();
        sprites[i].setImage(ExAssets::exnPath(dir + QString::fromLatin1(it.file)));
        sprites[i].x = ox + pc(it.dx);
        sprites[i].y = oy + pc(it.dy) - 50;
        sprites[i].name = QStringLiteral("pic");
        sprites[i].word = QString::fromLatin1(it.file);
    }
}

// ---------------- 1.2.1 ----------------
//
// SeriesInfo: docX0/docStep — координаты докторской панели, scale — 60 (месяцы 50),
// cellDocY / poolDocY — y ячеек и y пула; left — Left uprSpace.movingPictures.

MPicturesEngine::SeriesInfo MPicturesEngine::seriesInfo(const QString &material) const {
    SeriesInfo s;
    if (material == QStringLiteral("Дни недели")) {
        s = {QStringLiteral("days"), 7, QStringLiteral("void2.png"), QStringLiteral("bvoid2.png"), 133, 50, 140, 200, {6, 5, 2}};
        s.docX0 = 10;
        s.scale = 60;
    } else if (material == QStringLiteral("Месяцы")) {
        s = {QStringLiteral("month"), 12, QStringLiteral("void1.png"), QStringLiteral("bvoid1.png"), 77, 50, 140, 0, {10, 7, 2}};
        s.docX0 = 10;
        s.scale = 50;
    } else if (material == QStringLiteral("Цвета радуги")) {
        s = {QStringLiteral("colors"), 7, QStringLiteral("void2.png"), QStringLiteral("bvoid2.png"), 130, 130, 200, 250, {6, 5, 2}};
        s.docX0 = 10;
        s.scale = 60;
    } else {
        s = {QStringLiteral("numbers"), 10, QStringLiteral("void1.png"), QStringLiteral("bvoid1.png"), 93, 50, 140, 200, {9, 6, 2}};
        s.docX0 = 0;
        s.scale = 60;
    }
    return s;
}

void MPicturesEngine::build121() {
    // p1: функция, p2: "направленность;материал;сложность"
    const QStringList pr = p2.split(QLatin1Char(';'));
    const QString dirText = pr.value(0);
    const QString material = pr.value(1);
    const int level = qBound(1, pr.value(2).toInt(), 3);
    m_series = seriesInfo(material);
    const SeriesInfo &s = m_series;
    // uprSpace: Top = 100 (+14 pictureBox); Left по материалу (pictureBox1.Left = 0)
    const int top = 100 + kBoxY;
    const bool reproduce = p1 == QStringLiteral("Воспроизведение ряда");
    const bool backward = dirText == QStringLiteral("Обратная");
    const QString base = QStringLiteral("1.2.1/");
    m_seriesCount = s.count;

    auto cellX = [&](int n) { return s.left + pc(s.docX0 + (n - 1) * s.docStep, s.scale); };
    auto itemFile = [&](int n) { return ExAssets::exnPath(base + s.dir + QLatin1Char('/') + QString::number(n) + QStringLiteral(".png")); };
    const int cellY = top + pc(s.cellDocY, s.scale);
    const int poolY = top + pc(s.poolDocY, s.scale);

    if (reproduce) {
        // Воспроизведение: ряд показывается в одной строке (doctor y = 140), для «Обратная» — 10..1
        for (int k = 0; k < s.count; ++k) {
            const int n = backward ? s.count - k : k + 1;
            const int i = addSprite();
            sprites[i].setImage(itemFile(n));
            sprites[i].x = cellX(k + 1);
            sprites[i].y = top + pc(140, s.scale);
            sprites[i].name = QStringLiteral("show") + QString::number(n);
        }
        block = true;
        return;
    }
    m_dir = backward ? -1 : 1;
    const int from = s.levels[level - 1];
    const int prefilled = from - 1;
    // ячейки
    for (int n = 1; n <= s.count; ++n) {
        const int i = addSprite();
        sprites[i].setImage(ExAssets::exnPath(base + s.voidImg));
        sprites[i].x = cellX(n);
        sprites[i].y = cellY;
        sprites[i].name = QStringLiteral("cell") + QString::number(n);
    }
    // предзаполненные элементы
    QVector<int> rest;
    if (!backward) {
        for (int n = 1; n <= prefilled; ++n) {
            const int i = addSprite();
            sprites[i].setImage(itemFile(n));
            sprites[i].x = cellX(n);
            sprites[i].y = cellY;
            sprites[i].name = QStringLiteral("fix") + QString::number(n);
        }
        for (int n = from; n <= s.count; ++n) {
            rest.append(n);
        }
        m_pointLine = from;
    } else {
        for (int n = s.count; n > s.count - prefilled; --n) {
            const int i = addSprite();
            sprites[i].setImage(itemFile(n));
            sprites[i].x = cellX(n);
            sprites[i].y = cellY;
            sprites[i].name = QStringLiteral("fix") + QString::number(n);
        }
        for (int n = 1; n <= s.count - prefilled; ++n) {
            rest.append(n);
        }
        m_pointLine = s.count - prefilled;
    }
    rest = shuffled(rest);
    m_home.clear();
    for (int k = 0; k < rest.size(); ++k) {
        const int i = addSprite();
        sprites[i].setImage(itemFile(rest[k]));
        sprites[i].x = cellX(k + 1);
        sprites[i].y = poolY;
        // pclassSel.movable = false: элемент выбирается щелчком, а не перетаскиванием
        sprites[i].name = QStringLiteral("row") + QString::number(rest[k]);
    }
    {
        const int i = addSprite();
        if (material == QStringLiteral("Цвета радуги")) {
            // doctor (10, 50) -> patient scale 100/60
            sprites[i].setImage(ExAssets::exnPath(base + QStringLiteral("rcolors.png")));
            sprites[i].x = cellX(1);
            sprites[i].y = top + pc(50, s.scale);
            sprites[i].name = QStringLiteral("rcolors");
            sprites[i].visible = m_hintVisible;
        } else {
            sprites[i].visible = false;
            sprites[i].name = QStringLiteral("rcolors");
        }
    }
    // подсветка текущей ячейки: pclassSel.border = синяя рамка 8px (bvoid в оригинале закомментирован)
    const int ci = indexByName(QStringLiteral("cell") + QString::number(m_pointLine));
    if (ci >= 0) {
        sprites[ci].border = true;
    }
    m_home.resize(sprites.size());
    for (int i = 0; i < sprites.size(); ++i) {
        m_home[i] = QPoint(sprites[i].x, sprites[i].y);
    }
}

void MPicturesEngine::releaseSeries() {
    // Оригинал: проверяется только имя спрайта (положение отпускания не важно);
    // щелчок по любому другому спрайту (ячейка, уже стоящий элемент) — ошибка.
    const int mv = m_moving;
    if (mv < 0 || mv >= sprites.size()) {
        return;
    }
    if (sprites[mv].name == QStringLiteral("row") + QString::number(m_pointLine)) {
        const int n = m_pointLine;
        const int ci = indexByName(QStringLiteral("cell") + QString::number(n));
        if (ci >= 0) {
            sprites[mv].x = sprites[ci].x;
            sprites[mv].y = sprites[ci].y;
            sprites[ci].border = false;
        }
        ExAssets::playCorrect();
        m_pointLine += m_dir;
        if (m_pointLine < 1 || m_pointLine > m_series.count) {
            m_seriesDone = true;
            block = true;
            emit resultRecorded(false);
        } else {
            const int ni = indexByName(QStringLiteral("cell") + QString::number(m_pointLine));
            if (ni >= 0) {
                sprites[ni].border = true;
            }
        }
    } else {
        // redSelect + minuteTimer(1 c): красная подсветка снимается, спрайт остаётся на месте
        sprites[mv].red = true;
        ExAssets::playIncorrect();
        QTimer::singleShot(1000, this, [this]() {
            for (ExSprite &sp : sprites) {
                sp.red = false;
            }
            emit changed();
        });
    }
    emit changed();
}

// ---------------- 1.2.3 ----------------

void MPicturesEngine::build123() {
    // p1: Запоминание | Устно | С перемещением ; p2: "1" данные, "2" карточки
    if (p2 == QLatin1String("1")) {
        // 11.1: заголовки «ФИО: », «Адрес: », «Телефон: » в начале строк.
        const QStringList lines = {fio, address, phone};
        static const char *prefixes[3] = {"ФИО: ", "Адрес: ", "Телефон: "};
        static const int ys[3] = {450, 510, 570};
        for (int k = 0; k < 3; ++k) {
            const int i = addSprite();
            sprites[i].setText(QString::fromUtf8(prefixes[k]) + lines[k].trimmed(), 40);
            sprites[i].setCenterX(1920);
            sprites[i].x += kBoxX;
            sprites[i].y = kBoxY + ys[k];
            sprites[i].name = QStringLiteral("info");
        }
        return;
    }
    if (p2 != QLatin1String("2")) {
        return;
    }
    const QString base = QStringLiteral("1.2.3/");
    const int ex1 = ((currentEx - 1) % 10) + 1;
    const int ex2 = (ex1 % 10) + 1;
    const int exs[2] = {ex1, ex2};
    const bool moving = p1 == QStringLiteral("С перемещением");
    const bool full = p1 == QStringLiteral("Запоминание");
    const bool oral = p1 == QStringLiteral("Устно");
    // dFx = 150, dFy = 5, dAx = 5, dAy = 40, dTx = 1, dTy = 70
    const int cardX = moving ? 50 : 200;
    const int cardY[2] = {240, 440};
    for (int c = 0; c < 2; ++c) {
        int i = addSprite();
        sprites[i].setImage(ExAssets::exnPath(base + QStringLiteral("tm") + QString::number(c + 1) + QStringLiteral(".png")));
        sprites[i].x = kBoxX + cardX;
        sprites[i].y = kBoxY + cardY[c];
        sprites[i].name = QStringLiteral("card") + QString::number(c + 1);
        i = addSprite();
        sprites[i].setImage(ExAssets::exnPath(base + QStringLiteral("f") + QString::number(exs[c]) + QStringLiteral(".png")), 85);
        sprites[i].x = kBoxX + cardX + 150;
        sprites[i].y = kBoxY + cardY[c] + 5;
        sprites[i].name = QStringLiteral("fio") + QString::number(c + 1);
        // 11.2: «Устно» — карточки у специалиста заполнены.
        if (full || oral) {
            // a: (f.x + 5, f.y + 40); t: (a.x + 1, a.y + 70).
            int j = addSprite();
            sprites[j].setImage(ExAssets::exnPath(base + QStringLiteral("a") + QString::number(exs[c]) + QStringLiteral(".png")), 85);
            sprites[j].x = sprites[i].x + 5;
            sprites[j].y = sprites[i].y + 40;
            sprites[j].name = QStringLiteral("adress") + QString::number(c + 1);
            const int t = addSprite();
            sprites[t].setImage(ExAssets::exnPath(base + QStringLiteral("t") + QString::number(exs[c]) + QStringLiteral(".png")), 85);
            sprites[t].x = sprites[j].x + 1;
            sprites[t].y = sprites[j].y + 70;
            sprites[t].name = QStringLiteral("tel") + QString::number(c + 1);
        }
    }
    if (moving) {
        // 11.3: сначала «hidden» (ключ врача), затем пул — перетаскиваемые рисуются НАД.
        for (int c = 0; c < 2; ++c) {
            const int a = addSprite();
            sprites[a].setImage(ExAssets::exnPath(base + QStringLiteral("a") + QString::number(exs[c]) + QStringLiteral(".png")), 85);
            sprites[a].x = kBoxX + 50 + 150;
            sprites[a].y = kBoxY + 240 + 40 + c * 200;
            sprites[a].name = QStringLiteral("hidden");
            sprites[a].doctorOnly = true;
            const int t = addSprite();
            sprites[t].setImage(ExAssets::exnPath(base + QStringLiteral("t") + QString::number(exs[c]) + QStringLiteral(".png")), 85);
            sprites[t].x = kBoxX + 50 + 150;
            sprites[t].y = kBoxY + 240 + 115 + c * 200;
            sprites[t].name = QStringLiteral("hidden");
            sprites[t].doctorOnly = true;
        }
        // Подписи справа: adress1, adress2, tel1, tel2
        static const char *kinds[4] = {"a", "a", "t", "t"};
        static const char *names[4] = {"adress", "adress", "tel", "tel"};
        static const int which[4] = {0, 1, 0, 1};
        for (int k = 0; k < 4; ++k) {
            const int c = which[k];
            const int i = addSprite();
            sprites[i].setImage(ExAssets::exnPath(base + QString::fromLatin1(kinds[k]) + QString::number(exs[c]) + QStringLiteral(".png")), 85);
            sprites[i].x = kBoxX + 530;
            sprites[i].y = kBoxY + 240 + k * 90;
            sprites[i].name = QString::fromLatin1(names[k]) + QString::number(c + 1);
            sprites[i].movable = true;
        }
        m_home.resize(sprites.size());
        for (int i = 0; i < sprites.size(); ++i) {
            m_home[i] = QPoint(sprites[i].x, sprites[i].y);
        }
    }
}

// ---------------- 2.2.1 ----------------

void MPicturesEngine::build221() {
    // doctor: x = y = 0 -> patient 0 * 100 / 70, смещение pictureBox (48, 14)
    const int n = qBound(1, currentEx, 20);
    const int i = addSprite();
    sprites[i].setImage(ExAssets::exnPath(QStringLiteral("2.2.1/") + QString::number(n) + QStringLiteral(".png")));
    sprites[i].x = kBoxX;
    sprites[i].y = kBoxY;
    sprites[i].name = QStringLiteral("story");
}

// 7.1.3: 4×4 сетка цифр разными шрифтами; пара с одинаковым первым символом имени → «… копия.png».
void MPicturesEngine::build713() {
    const int level = qBound(1, currentEx, 3);
    QDir dir(ExAssets::exnPath(QStringLiteral("7.1.3/%1").arg(level)));
    QStringList files = dir.entryList(QStringList() << QStringLiteral("*.png"), QDir::Files, QDir::Name);
    QStringList stems;
    for (const QString &f : files) {
        if (!f.contains(QStringLiteral("копия"))) {
            stems.append(QFileInfo(f).completeBaseName());
        }
    }
    if (stems.size() < 16) {
        return;
    }
    QVector<int> order(16);
    for (int i = 0; i < 16; ++i) {
        order[i] = i;
    }
    order = shuffled(order);
    int count = 0;
    for (int row = 0; row < 4; ++row) {
        int docX = 100;
        const int docY = 100 + row * 130;
        for (int col = 0; col < 4; ++col) {
            Q_UNUSED(col);
            const QString stem = stems[order[count++]];
            const int i = addSprite();
            // Пациент: smaller=100; врач строил при 70 — шаг по ширине 70%, координаты *100/70
            sprites[i].setImage(dir.absoluteFilePath(stem + QStringLiteral(".png")), 100);
            const int docW = sprites[i].w * 70 / 100;
            sprites[i].x = pc(docX) + kBoxX;
            sprites[i].y = pc(docY) + kBoxY;
            sprites[i].name = stem;
            docX += docW;
        }
    }
}

// 7.1.4: две сетки 3×4 (o / os); совпадение имён → «зелёный» PNG.
void MPicturesEngine::build714() {
    const int level = qBound(1, currentEx, 3);
    auto loadGrid = [&](const QString &sub, int docY0, int countTarget) {
        QDir dir(ExAssets::exnPath(QStringLiteral("7.1.4/%1").arg(sub)));
        QStringList files = dir.entryList(QStringList() << QStringLiteral("*.png"), QDir::Files, QDir::Name);
        QStringList stems;
        for (const QString &f : files) {
            if (!f.contains(QStringLiteral("копия")) && !f.contains(QStringLiteral("зеленый"))) {
                stems.append(QFileInfo(f).completeBaseName());
            }
        }
        if (stems.isEmpty()) {
            return;
        }
        QVector<int> order(stems.size());
        for (int i = 0; i < order.size(); ++i) {
            order[i] = i;
        }
        order = shuffled(order);
        const int n = qMin(countTarget, order.size());
        int idx = 0;
        for (int row = 0; row < 3 && idx < n; ++row) {
            int docX = 100;
            const int docY = docY0 + row * 83;
            for (int col = 0; col < 4 && idx < n; ++col) {
                const QString stem = stems[order[idx++]];
                const int i = addSprite();
                sprites[i].setImage(dir.absoluteFilePath(stem + QStringLiteral(".png")), 70);
                sprites[i].x = pc(docX) + kBoxX;
                sprites[i].y = pc(docY) + kBoxY;
                sprites[i].name = stem;
                sprites[i].name2 = sub; // o vs os
                docX = int((sprites[i].x - kBoxX) * 70 / 100) + sprites[i].w;
            }
        }
    };
    loadGrid(QString::number(level) + QStringLiteral("o"), 20, 12);
  // 3 ряда × 83 + зазор 20+30 как d7.1.4
    loadGrid(QString::number(level) + QStringLiteral("os"), 20 + 3 * 83 + 50, 12);
}

// 7.1.5: пример + цифровая клавиатура; Done сверяет m_mathInput с m_mathAnswer.
void MPicturesEngine::build715() {
    const bool single = (p2 != QStringLiteral("Двузначные"));
    auto rnd = [](int a, int b) { return a + int(QRandomGenerator::global()->bounded(b - a + 1)); };
    int x = 0, y = 0, z = 0, w = 0;
    QString expr;
    if (m_mathAnswer.isEmpty() || m_mathExpr.isEmpty()) {
        if (p1 == QStringLiteral("x+y=?")) {
            x = single ? rnd(0, 9) : rnd(11, 99);
            y = rnd(0, 9);
            z = x + y;
            expr = QStringLiteral("%1+%2=").arg(x).arg(y);
            m_mathAnswer = QString::number(z);
        } else if (p1 == QStringLiteral("x-y=?")) {
            do {
                x = single ? rnd(0, 9) : rnd(11, 99);
                y = rnd(0, 9);
                z = x - y;
            } while (z < 0);
            expr = QStringLiteral("%1-%2=").arg(x).arg(y);
            m_mathAnswer = QString::number(z);
        } else if (p1 == QStringLiteral("x:y=?")) {
            y = rnd(1, 9);
            z = rnd(1, 9);
            x = y * z;
            expr = QStringLiteral("%1:%2=").arg(x).arg(y);
            m_mathAnswer = QString::number(z);
        } else if (p1 == QStringLiteral("x+y+z=?")) {
            x = rnd(0, 9);
            y = rnd(0, 9);
            z = rnd(0, 9);
            w = x + y + z;
            expr = QStringLiteral("%1+%2+%3=").arg(x).arg(y).arg(z);
            m_mathAnswer = QString::number(w);
        } else if (p1 == QStringLiteral("x+y-z=?")) {
            do {
                x = rnd(0, 9);
                y = rnd(0, 9);
                z = rnd(0, 9);
                w = x + y - z;
            } while (w < 0);
            expr = QStringLiteral("%1+%2-%3=").arg(x).arg(y).arg(z);
            m_mathAnswer = QString::number(w);
        } else { // x?y=z
            x = rnd(0, 9);
            y = rnd(0, 9);
            z = x + y;
            expr = QStringLiteral("%1?%2=%3").arg(x).arg(y).arg(z);
            m_mathAnswer = QStringLiteral("+");
        }
    }
    if (!m_mathExpr.isEmpty()) {
        expr = m_mathExpr;
    }
    if (expr.isEmpty()) {
        return;
    }
    m_mathExpr = expr;

    const int title = addSprite();
    sprites[title].setText(QStringLiteral("Введите правильный ответ"), 28, Qt::black);
    sprites[title].x = (1920 - sprites[title].w) / 2;
    sprites[title].y = 120;
    sprites[title].name = QStringLiteral("txt");

    const int eq = addSprite();
    sprites[eq].setText(expr + m_mathInput, 44, Qt::black);
    sprites[eq].x = (1920 - sprites[eq].w) / 2;
    sprites[eq].y = 280;
    sprites[eq].name = QStringLiteral("expr");

    // Клавиатура 0–9, clean (x), enter
    const QStringList keys = {QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3"),
                              QStringLiteral("4"), QStringLiteral("5"), QStringLiteral("6"),
                              QStringLiteral("7"), QStringLiteral("8"), QStringLiteral("9"),
                              QStringLiteral("x"), QStringLiteral("0"), QStringLiteral("enter")};
    int kx = 700;
    int ky = 450;
    for (int i = 0; i < keys.size(); ++i) {
        const QString &k = keys[i];
        const QString file = (k == QLatin1String("x")) ? QStringLiteral("x.png")
                             : (k == QLatin1String("enter")) ? QStringLiteral("enter.png")
                                                            : (k + QStringLiteral(".png"));
        const int ki = addSprite();
        sprites[ki].setImage(ExAssets::exnPath(QStringLiteral("7.1.5/") + file));
        sprites[ki].x = kx;
        sprites[ki].y = ky;
        sprites[ki].name = QStringLiteral("key_") + k;
        kx += sprites[ki].w + 10;
        if ((i + 1) % 3 == 0) {
            kx = 700;
            ky += sprites[ki].h + 10;
        }
    }
    if (p1 == QStringLiteral("x?y=z")) {
        static const char *ops[] = {"-", ":", "+", "x"};
        int ox = 350;
        for (int o = 0; o < 4; ++o) {
            const QString opCh = QString::fromLatin1(ops[o]);
            const QString file =
                (opCh == QLatin1String(":")) ? QStringLiteral("r.png") : (opCh + QStringLiteral(".png"));
            const int oi = addSprite();
            sprites[oi].setImage(ExAssets::exnPath(QStringLiteral("7.1.5/") + file), 80);
            sprites[oi].x = ox;
            sprites[oi].y = 550;
            sprites[oi].name = QStringLiteral("key_op");
            sprites[oi].name2 = QString::fromLatin1(ops[o]);
            ox += sprites[oi].w + 50;
        }
    }
    addDoneButton(pc(1500 - 250), pc(600 + 135));
}

void MPicturesEngine::setClockTime(const QString &timeUnderscore) {
    const QStringList tmp = timeUnderscore.split(QLatin1Char('_'));
    if (tmp.size() < 2) {
        return;
    }
    const int mi = indexByName(QStringLiteral("marray"));
    const int hi = indexByName(QStringLiteral("harray"));
    if (mi < 0 || hi < 0) {
        return;
    }
    bool ok = false;
    const int mins = tmp[1].toInt(&ok);
    if (!ok) {
        return;
    }
    sprites[mi].angle = mins * 6.0 + 30 * 6.0;
    const double pr = mins * 100.0 / 60.0;
    const double hour = tmp[0].toDouble() + pr / 100.0;
    const double tomin = std::floor((hour - 12.0) * 5.0);
    sprites[hi].angle = tomin * 6.0 + 45 * 6.0;
}

QString MPicturesEngine::getClockTime() const {
    const int mi = indexByName(QStringLiteral("marray"));
    const int hi = indexByName(QStringLiteral("harray"));
    if (mi < 0 || hi < 0) {
        return {};
    }
    int min = int(sprites[mi].angle / 6.0) - 30;
    double hours = std::floor((sprites[hi].angle / 6.0 - 45.0) / 5.0) + 12.0;
    if (min < 0) {
        min += 60;
    }
    return QStringLiteral("%1:%2").arg(int(hours)).arg(min);
}

void MPicturesEngine::stepClockHand(bool right) {
    const QString hand = m_clockHand == QStringLiteral("hour") ? QStringLiteral("harray") : QStringLiteral("marray");
    const int i = indexByName(hand);
    if (i < 0) {
        return;
    }
    sprites[i].angle += right ? 1.0 : -1.0;
    emit changed();
}

// 7.1.8: образец справа, часы слева, поворот стрелок, done с допуском ±0.3 ч/мин.
void MPicturesEngine::build718() {
    const QStringList lines = ExAssets::readLines(ExAssets::exnPath(QStringLiteral("7.1.8/data.txt")));
    const int ex = qBound(1, currentEx, lines.size());
    if (lines.isEmpty()) {
        return;
    }
    m_clockAnswer = lines.at(ex - 1).trimmed();
    const QString base = QStringLiteral("7.1.8/");

    const int title = addSprite();
    sprites[title].setText(QStringLiteral("Установите время на часах слева, как на часах справа"), 20, Qt::black);
    sprites[title].setCenterX(1920);
    sprites[title].y = pc(100 + 98);

    const QString samplePng = base + QString::number(ex) + QStringLiteral(". ") + m_clockAnswer + QStringLiteral(".png");
    const int sample = addSprite();
    sprites[sample].setImage(ExAssets::exnPath(samplePng), 80);
    sprites[sample].x = pc(1300 - 150);
    sprites[sample].y = pc(300);

    const int clock = addSprite();
    sprites[clock].setImage(ExAssets::exnPath(base + QStringLiteral("clock2.png")), 80);
    sprites[clock].x = pc(310);
    sprites[clock].y = pc(300);
    sprites[clock].name = QStringLiteral("clock");

    const int bx = pc(310);
    const int by = pc(300);
    const int mHand = addSprite();
    sprites[mHand].setImage(ExAssets::exnPath(base + QStringLiteral("marray.png")), 80);
    sprites[mHand].x = bx + pc(277 * 80 / 100);
    sprites[mHand].y = by + pc(301 * 80 / 100);
    sprites[mHand].name = QStringLiteral("marray");
    sprites[mHand].pivotX = bx + pc(295 * 80 / 100);
    sprites[mHand].pivotY = by + pc(304 * 80 / 100);

    const int hHand = addSprite();
    sprites[hHand].setImage(ExAssets::exnPath(base + QStringLiteral("harray.png")), 80);
    sprites[hHand].x = bx + pc(300 * 80 / 100);
    sprites[hHand].y = by + pc(283 * 80 / 100);
    sprites[hHand].name = QStringLiteral("harray");
    sprites[hHand].pivotX = bx + pc(295 * 80 / 100);
    sprites[hHand].pivotY = by + pc(304 * 80 / 100);

    const int bright = addSprite();
    sprites[bright].setImage(ExAssets::exnPath(base + QStringLiteral("right.png")), 100);
    sprites[bright].x = pc(830);
    sprites[bright].y = pc(520);
    sprites[bright].name = QStringLiteral("bright");

    const int bleft = addSprite();
    sprites[bleft].setImage(ExAssets::exnPath(base + QStringLiteral("left.png")), 100);
    sprites[bleft].x = pc(90);
    sprites[bleft].y = pc(520);
    sprites[bleft].name = QStringLiteral("bleft");

    const int bmin = addSprite();
    sprites[bmin].setImage(ExAssets::exnPath(base + QStringLiteral("mon.png")), 100);
    sprites[bmin].x = pc(90 + 280);
    sprites[bmin].y = pc(820);
    sprites[bmin].name = QStringLiteral("bmin");

    const int bhour = addSprite();
    sprites[bhour].setImage(ExAssets::exnPath(base + QStringLiteral("hoff.png")), 100);
    sprites[bhour].x = sprites[bmin].x + sprites[bmin].w;
    sprites[bhour].y = pc(820);
    sprites[bhour].name = QStringLiteral("bhour");

    addDoneButton(pc(1500 + 40), pc(800 + 35));
    setClockTime(QStringLiteral("13_10"));
}

// 7.1.7: одна наложенная картинка; p1=уровень 1..3, p3=« Подсказка» или пусто.
void MPicturesEngine::build717() {
    const int level = qBound(1, p1.toInt() > 0 ? p1.toInt() : 1, 3);
    const int ex = qBound(1, currentEx, 9);
    const QString hint = p3; // « Подсказка» или ""
    const QString path = ExAssets::exnPath(
        QStringLiteral("7.1.7/%1/%1.%2%3.png").arg(level).arg(ex).arg(hint));
    const int i = addSprite();
    sprites[i].setImage(path);
    if (!sprites[i].pix.isNull()) {
        sprites[i].w = sprites[i].pix.width();
        sprites[i].h = sprites[i].pix.height();
    }
    sprites[i].x = (1920 - sprites[i].w) / 2;
    sprites[i].y = 120;
    sprites[i].name = QStringLiteral("pic");
}

// 7.1.9: вертикальный текст; p1 = down|up.
void MPicturesEngine::build719() {
    const QStringList lines = ExAssets::readLines(ExAssets::exnPath(QStringLiteral("7.1.9/data.txt")));
    if (currentEx < 1 || currentEx > lines.size()) {
        return;
    }
    const QStringList parts = lines[currentEx - 1].split(QLatin1Char(';'));
    if (parts.size() < 2) {
        return;
    }
    const bool down = (p1 != QStringLiteral("up"));
    const QStringList wordsDown = parts[0].trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    const QStringList wordsUp = parts[1].trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    int docX = 700;
    const int colStep = 100;
    for (int wi = 0; wi < wordsDown.size(); ++wi) {
        const QString w = down ? wordsDown.at(wi) : wordsUp.value(wi);
        int docY = 220;
        for (QChar ch : w) {
            const int i = addSprite();
            sprites[i].setText(QString(ch), 70, Qt::black);
            sprites[i].x = pc(docX);
            sprites[i].y = pc(docY);
            sprites[i].name = QStringLiteral("ch");
            docY += 70;
        }
        docX += colStep;
    }
    const QString arrowFile = down ? QStringLiteral("adown.png") : QStringLiteral("aup.png");
    const int ar = addSprite();
    sprites[ar].setImage(ExAssets::exnPath(QStringLiteral("7.1.9/") + arrowFile), 100);
    sprites[ar].x = pc(600);
    sprites[ar].y = pc(350);
}

// ---------------- ввод ----------------

void MPicturesEngine::patientPress(const QPoint &p) {
    ExEngine::patientPress(p);
    if (m_moving < 0 || m_moving >= sprites.size()) {
        return;
    }
    ExSprite &s = sprites[m_moving];
    // 9.1: клик по подсказке «Цвета радуги» ни на что не влияет.
    if (s.name == QLatin1String("rcolors")) {
        m_moving = -1;
        m_dragging = false;
        return;
    }
    if (s.name == QLatin1String(kDoneName) || selectableOnClick(s)
        || runtime == QLatin1String("7.1.3") || runtime == QLatin1String("7.1.4")
        || runtime == QLatin1String("7.1.5") || runtime == QLatin1String("7.1.8")) {
        m_dragging = false;
    }
    if (runtime == QLatin1String("7.1.8") && (s.name == QLatin1String("bright") || s.name == QLatin1String("bleft"))) {
        m_clockStepRight = (s.name == QLatin1String("bright"));
        m_clockTimer.start();
    }
}

bool MPicturesEngine::selectableOnClick(const ExSprite &s) const {
    return s.name == QLatin1String("pic") &&
           (runtime == QLatin1String("1.1.4") || (runtime == QLatin1String("1.1.2") && p1 != QLatin1String("2")));
}

void MPicturesEngine::patientRelease(const QPoint &p) {
    const int mv = m_moving;
    const bool wasDragging = m_dragging;
    ExEngine::patientRelease(p);
    m_clockTimer.stop();
    if (runtime == QLatin1String("7.1.8") && mv >= 0 && mv < sprites.size() && !block) {
        const QString &nm = sprites[mv].name;
        if (nm == QLatin1String("bmin") && m_clockHand == QStringLiteral("hour")) {
            m_clockHand = QStringLiteral("min");
            sprites[mv].setImage(ExAssets::exnPath(QStringLiteral("7.1.8/mon.png")), 100);
            const int hi = indexByName(QStringLiteral("bhour"));
            if (hi >= 0) {
                sprites[hi].setImage(ExAssets::exnPath(QStringLiteral("7.1.8/hoff.png")), 100);
            }
            emit changed();
            return;
        }
        if (nm == QLatin1String("bhour") && m_clockHand == QStringLiteral("min")) {
            m_clockHand = QStringLiteral("hour");
            sprites[mv].setImage(ExAssets::exnPath(QStringLiteral("7.1.8/hon.png")), 100);
            const int mi = indexByName(QStringLiteral("bmin"));
            if (mi >= 0) {
                sprites[mi].setImage(ExAssets::exnPath(QStringLiteral("7.1.8/moff.png")), 100);
            }
            emit changed();
            return;
        }
        if (nm == QLatin1String("bright") || nm == QLatin1String("bleft")) {
            stepClockHand(nm == QLatin1String("bright"));
            return;
        }
        if (nm == QLatin1String(kDoneName) && !m_clockAnswer.isEmpty()) {
            QString time = getClockTime();
            time.replace(QLatin1Char(':'), QLatin1Char('_'));
            QStringList tgt = m_clockAnswer.split(QLatin1Char('_'));
            QStringList cur = time.split(QLatin1Char('_'));
            if (tgt.size() >= 2 && cur.size() >= 2) {
                double th = tgt[0].toDouble();
                double ch = cur[0].toDouble();
                if (th > 12) {
                    th -= 12;
                }
                if (ch > 12) {
                    ch -= 12;
                }
                const double raz1 = std::abs(th - ch);
                const double raz2 = std::abs(tgt[1].toDouble() - std::abs(cur[1].toDouble()));
                const bool ok = raz1 < 0.3 && raz2 < 0.3;
                const int ci = indexByName(QStringLiteral("clock"));
                if (ci >= 0) {
                    sprites[ci].green = ok;
                    sprites[ci].red = !ok;
                }
                finishDone(!ok);
                emit resultRecorded(!ok);
            }
            return;
        }
    }
    if (runtime == QLatin1String("7.1.5") && mv >= 0 && mv < sprites.size() && !block) {
        const QString &nm = sprites[mv].name;
        if (nm == QLatin1String("key_op")) {
            const int maxLen = (p1 == QStringLiteral("x?y=z")) ? 1 : 4;
            if (m_mathInput.size() < maxLen) {
                m_mathInput = sprites[mv].name2;
            }
            rebuild(false);
            return;
        }
        if (nm.startsWith(QStringLiteral("key_"))) {
            const QString key = nm.mid(4);
            if (key == QLatin1String("x")) {
                m_mathInput.clear();
            } else if (key == QLatin1String("enter")) {
                return;
            } else {
                const int maxLen = (p1 == QStringLiteral("x?y=z")) ? 1 : 4;
                if (m_mathInput.size() < maxLen) {
                    m_mathInput += key;
                }
            }
            rebuild(false);
            return;
        }
        if (nm == QLatin1String(kDoneName) && !m_mathInput.isEmpty()) {
            QString typed = m_mathInput;
            if (p1 == QStringLiteral("x?y=z") && typed == QLatin1String("x")) {
                typed = QStringLiteral("*");
            }
            if (p1 == QStringLiteral("x?y=z") && typed == QLatin1String("r")) {
                typed = QStringLiteral(":");
            }
            const bool ok = (typed == m_mathAnswer);
            finishDone(!ok);
            emit resultRecorded(!ok);
            return;
        }
    }
    if (runtime == QLatin1String("7.1.3") && mv >= 0 && mv < sprites.size() && !block) {
        ExSprite &s = sprites[mv];
        if (s.name == QLatin1String("ok") || s.name == QLatin1String("nok")) {
            return;
        }
        if (m_pairSel < 0) {
            m_pairSel = mv;
            s.border = true;
            emit changed();
            return;
        }
        if (m_pairSel == mv) {
            return;
        }
        ExSprite &a = sprites[m_pairSel];
        if (a.name.isEmpty() || s.name.isEmpty()) {
            return;
        }
        if (a.name.at(0) != s.name.at(0)) {
            a.red = true;
            s.red = true;
            a.border = false;
            ExAssets::playIncorrect();
            emit resultRecorded(true);
            const int cleared = m_pairSel;
            m_pairSel = -1;
            QTimer::singleShot(600, this, [this, cleared, mv]() {
                if (cleared >= 0 && cleared < sprites.size()) {
                    sprites[cleared].red = false;
                }
                if (mv >= 0 && mv < sprites.size()) {
                    sprites[mv].red = false;
                }
                emit changed();
            });
            emit changed();
            return;
        }
        // Совпадение: заменить на «… копия.png»
        const int level = qBound(1, currentEx, 3);
        const QString dir = ExAssets::exnPath(QStringLiteral("7.1.3/%1/").arg(level));
        a.setImage(dir + a.name + QStringLiteral(" копия.png"), 100);
        s.setImage(dir + s.name + QStringLiteral(" копия.png"), 100);
        a.border = false;
        a.name = QStringLiteral("ok");
        s.name = QStringLiteral("ok");
        m_pairSel = -1;
        ExAssets::playCorrect();
        emit resultRecorded(false);
        emit changed();
        return;
    }
    if (runtime == QLatin1String("7.1.4") && mv >= 0 && mv < sprites.size() && !block) {
        static const QSet<QString> traps = {QStringLiteral("IIIV"), QStringLiteral("IIII"), QStringLiteral("XVX"),
                                           QStringLiteral("IIV"),  QStringLiteral("SX"),   QStringLiteral("RI")};
        ExSprite &s = sprites[mv];
        if (s.name == QLatin1String("ok")) {
            return;
        }
        if (m_pairSel >= 0 && m_pairSel != mv && sprites[m_pairSel].name2 == s.name2) {
            sprites[m_pairSel].border = false;
            m_pairSel = -1;
        }
        if (m_pairSel >= 0 && m_pairSel != mv) {
            ExSprite &a = sprites[m_pairSel];
            if (a.name != s.name) {
                a.red = true;
                s.red = true;
                a.border = false;
                ExAssets::playIncorrect();
                emit resultRecorded(true);
                m_pairSel = -1;
                QTimer::singleShot(600, this, [this]() {
                    clearMarks();
                    emit changed();
                });
                emit changed();
                return;
            }
            const int level = qBound(1, currentEx, 3);
            const QString sub = a.name2;
            const QString folder = QStringLiteral("7.1.4/%1/").arg(sub);
            a.setImage(ExAssets::exnPath(folder + a.name + QStringLiteral(" зеленый.png")), 70);
            s.setImage(ExAssets::exnPath(folder + s.name + QStringLiteral(" зеленый.png")), 70);
            a.name = QStringLiteral("ok");
            s.name = QStringLiteral("ok");
            a.border = false;
            m_pairSel = -1;
            ExAssets::playCorrect();
            emit resultRecorded(false);
            emit changed();
            return;
        }
        if (m_pairSel < 0) {
            if (traps.contains(s.name)) {
                s.red = true;
                ExAssets::playIncorrect();
                emit resultRecorded(true);
                QTimer::singleShot(600, this, [this]() {
                    clearMarks();
                    emit changed();
                });
                emit changed();
                return;
            }
            m_pairSel = mv;
            s.border = true;
            emit changed();
            return;
        }
    }
    if (mv < 0 || mv >= sprites.size() || block) {
        return;
    }
    // MouseUp → pressDone: по спрайту, на котором нажали
    if (sprites[mv].name == QLatin1String(kDoneName)) {
        if (runtime == QLatin1String("1.1.2")) {
            pressDone112();
        }
        emit changed();
        return;
    }
    // MouseUp: border переключается, если кнопку отпустили над той же картинкой.
    if (selectableOnClick(sprites[mv])) {
        if (sprites[mv].hit(p.x(), p.y())) {
            // 8.1 (беседа): только одна выделенная картинка.
            if (runtime == QLatin1String("1.1.4")) {
                const bool was = sprites[mv].border;
                for (ExSprite &sp : sprites) {
                    if (sp.name == QLatin1String("pic")) {
                        sp.border = false;
                    }
                }
                sprites[mv].border = !was;
            } else {
                sprites[mv].border = !sprites[mv].border;
            }
            emit changed();
        }
        return;
    }
    if (!wasDragging) {
        return;
    }
    if (runtime == QLatin1String("1.2.1")) {
        if (sprites[mv].name != QLatin1String("rcolors")) {
            releaseSeries();
        }
        return;
    }
    if (runtime == QLatin1String("1.1.2") && p1 == QLatin1String("2") && sprites[mv].name == QLatin1String("cap")) {
        // 5.1 / 7.2: зона drop = картинка + место подписи (и небольшой запас).
        const int off = label112Offset();
        const int n = m_pics.size();
        for (int k = 0; k < n; ++k) {
            const int pi = 2 * k + off;
            if (!captionDropZone(pi).contains(p)) {
                continue;
            }
            // Если на этом слоте уже лежит другая подпись — вернуть её домой.
            for (int j = 0; j < sprites.size(); ++j) {
                if (j == mv || sprites[j].name != QLatin1String("cap")) {
                    continue;
                }
                if (captionAtSlot(j, pi) && j < m_home.size()) {
                    sprites[j].x = m_home[j].x();
                    sprites[j].y = m_home[j].y();
                }
            }
            sprites[mv].x = sprites[pi].x;
            sprites[mv].y = sprites[pi].y + sprites[pi].h;
            const bool ok = sprites[pi].word == sprites[mv].word && dSay.contains(QString::number(pi));
            // Одна запись на картинку (последний бросок).
            for (int a = m_ans112.size() - 1; a >= 0; --a) {
                if (m_ans112[a].first == pi) {
                    m_ans112.removeAt(a);
                }
            }
            m_ans112.append(qMakePair(pi, ok));
            break;
        }
        emit changed();
        return;
    }
    if (runtime == QLatin1String("1.2.3") && sprites[mv].movable) {
        // 11.4: верно — встать в поле + correct; неверно — домой + incorrect.
        bool correct = false;
        for (int c = 1; c <= 2; ++c) {
            const int ci = indexByName(QStringLiteral("card") + QString::number(c));
            if (ci < 0 || !sprites[ci].hit(p.x(), p.y())) {
                continue;
            }
            if (sprites[mv].name == QStringLiteral("tel") + QString::number(c)) {
                sprites[mv].x = sprites[ci].x + 150;
                sprites[mv].y = sprites[ci].y + 114;
                correct = true;
            } else if (sprites[mv].name == QStringLiteral("adress") + QString::number(c)) {
                sprites[mv].x = sprites[ci].x + 150;
                sprites[mv].y = sprites[ci].y + 45;
                correct = true;
            }
            break;
        }
        if (correct) {
            ExAssets::playCorrect();
        } else {
            if (mv >= 0 && mv < m_home.size()) {
                sprites[mv].x = m_home[mv].x();
                sprites[mv].y = m_home[mv].y();
            }
            ExAssets::playIncorrect();
        }
        emit changed();
    }
}

void MPicturesEngine::doctorClick(const QPoint &p) {
    const int i = topAt(p, false);
    if (i < 0) {
        return;
    }
    if (runtime == QLatin1String("1.2.1")) {
        // 9.1: по rcolors клик запрещён. 9.2: у специалиста только одна подсказка-картинка.
        const QString &n = sprites[i].name;
        if (n == QLatin1String("rcolors")) {
            return;
        }
        if (n.startsWith(QLatin1String("row")) || n.startsWith(QLatin1String("fix"))) {
            const bool was = sprites[i].border;
            for (ExSprite &sp : sprites) {
                if (sp.name.startsWith(QLatin1String("row")) || sp.name.startsWith(QLatin1String("fix"))) {
                    sp.border = false;
                }
            }
            sprites[i].border = !was;
            emit changed();
        }
        return;
    }
    // В doctorMouseUp выбор картинок есть только у d1.1.2 (1.1.4 щелчок врача не обрабатывает)
    if (runtime != QLatin1String("1.1.2") || sprites[i].name != QLatin1String("pic")) {
        return;
    }
    // addSayIfEmpty / removeSayIfYes: выбор переключается по каждой картинке (допускается несколько)
    const QString key = QString::number(i);
    const QString word = sprites[i].word;
    if (dSay.contains(key)) {
        dSay.removeAll(key);
        sprites[i].dborder = false;
        // 5.3 / 7.4: снять выделение и с подходящей подписи.
        setMatchingCaptionHighlight(word, false);
    } else {
        dSay.append(key);
        sprites[i].dborder = true;
        setMatchingCaptionHighlight(word, true);
    }
    emit changed();
}
