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
            m_mathTemplate.clear();
            m_mathRevealed = false;
            m_hint.clear();
        }
        build715();
    } else if (runtime == QLatin1String("7.1.7")) {
        build717();
    } else if (runtime == QLatin1String("7.1.8")) {
        if (newPicks) {
            m_clockHand = QStringLiteral("hour");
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
    auto copyPathFor = [&](const QString &stem) -> QString {
        const QString exact = dir.absoluteFilePath(stem + QStringLiteral(" копия.png"));
        if (QFileInfo::exists(exact)) {
            return exact;
        }
        // «9.1 копия 2.png» и подобные
        const QString prefix = stem + QStringLiteral(" копия");
        for (const QString &f : files) {
            if (f.startsWith(prefix)) {
                return dir.absoluteFilePath(f);
            }
        }
        return {};
    };
    QStringList stems;
    for (const QString &f : files) {
        if (f.contains(QStringLiteral("копия"))) {
            continue;
        }
        const QString stem = QFileInfo(f).completeBaseName();
        // Только те, у кого есть «копия» — иначе при выборе пара «пропадёт»
        if (!copyPathFor(stem).isEmpty()) {
            stems.append(stem);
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
    const QColor selGreen(0, 180, 0);
    int count = 0;
    QVector<int> rowIdx;
    rowIdx.reserve(4);
    for (int row = 0; row < 4; ++row) {
        rowIdx.clear();
        const int docY = 100 + row * 130;
        const int y = pc(docY) + kBoxY;
        int rowW = 0;
        for (int col = 0; col < 4; ++col) {
            Q_UNUSED(col);
            const QString stem = stems[order[count++]];
            const int i = addSprite();
            sprites[i].setImage(dir.absoluteFilePath(stem + QStringLiteral(".png")), 100);
            sprites[i].y = y;
            sprites[i].name = stem;
            sprites[i].borderColor = selGreen;
            rowIdx.append(i);
            rowW += sprites[i].w;
        }
        int x = (1920 - rowW) / 2;
        for (int i : rowIdx) {
            sprites[i].x = x;
            x += sprites[i].w;
        }
    }
}

// 7.1.4: две сетки 3×4 без зазора; врач — o/os (с арабской подписью), пациент — / и s/ (без неё).
void MPicturesEngine::build714() {
    const int level = qBound(1, currentEx, 3);
    const int picScale = 100;
    const QColor selGreen(0, 180, 0);
    int yCursor = 60;
    auto loadGrid = [&](const QString &docSub, const QString &patSub, int countTarget) {
        QDir docDir(ExAssets::exnPath(QStringLiteral("7.1.4/%1").arg(docSub)));
        QDir patDir(ExAssets::exnPath(QStringLiteral("7.1.4/%1").arg(patSub)));
        QStringList files = docDir.entryList(QStringList() << QStringLiteral("*.png"), QDir::Files, QDir::Name);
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
        QVector<int> rowIdx;
        rowIdx.reserve(4);
        for (int row = 0; row < 3 && idx < n; ++row) {
            rowIdx.clear();
            int rowW = 0;
            int rowH = 0;
            for (int col = 0; col < 4 && idx < n; ++col) {
                Q_UNUSED(col);
                const QString stem = stems[order[idx++]];
                const int i = addSprite();
                const QString patFile = patDir.absoluteFilePath(stem + QStringLiteral(".png"));
                const QString docFile = docDir.absoluteFilePath(stem + QStringLiteral(".png"));
                // Пациент: без арабской цифры в углу; врач — вариант o/os с подписью.
                sprites[i].setImage(QFileInfo::exists(patFile) ? patFile : docFile, picScale);
                QPixmap docPm = ExAssets::pixmap(docFile);
                if (!docPm.isNull()) {
                    if (picScale != 100) {
                        docPm = docPm.scaled(docPm.width() * picScale / 100, docPm.height() * picScale / 100,
                                             Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
                    }
                    sprites[i].doctorPix = docPm;
                }
                sprites[i].y = yCursor;
                sprites[i].name = stem;
                sprites[i].name2 = patSub; // «1» / «1s» — папка для «зелёный.png»
                sprites[i].borderColor = selGreen;
                rowIdx.append(i);
                rowW += sprites[i].w;
                rowH = qMax(rowH, sprites[i].h);
            }
            int x = (1920 - rowW) / 2;
            for (int i : rowIdx) {
                sprites[i].x = x;
                x += sprites[i].w;
            }
            yCursor += rowH; // без отступа между блоками и рядами
        }
    };
    loadGrid(QString::number(level) + QStringLiteral("o"), QString::number(level), 12);
    yCursor += 48; // отступ между первым и вторым блоком соответствия
    loadGrid(QString::number(level) + QStringLiteral("os"), QString::number(level) + QStringLiteral("s"), 12);
}

// 7.1.5: врач — пример с ответом + «Ответ пациента»; пациент — пример с полем, клавиатура, Готово.
void MPicturesEngine::generate715() {
    const bool single = (p2 != QStringLiteral("Двузначные"));
    auto rnd = [](int a, int b) { return a + int(QRandomGenerator::global()->bounded(b - a + 1)); };
    int x = 0, y = 0, z = 0, w = 0;
    if (p1 == QStringLiteral("x+y=?")) {
        x = single ? rnd(0, 9) : rnd(11, 99);
        y = rnd(0, 9);
        z = x + y;
        m_mathTemplate = QStringLiteral("%1+%2=q").arg(x).arg(y);
        m_mathAnswer = QString::number(z);
    } else if (p1 == QStringLiteral("x-y=?")) {
        do {
            x = single ? rnd(0, 9) : rnd(11, 99);
            y = rnd(0, 9);
            z = x - y;
        } while (z < 0);
        m_mathTemplate = QStringLiteral("%1-%2=q").arg(x).arg(y);
        m_mathAnswer = QString::number(z);
    } else if (p1 == QStringLiteral("x:y=?")) {
        do {
            x = single ? rnd(1, 9) : rnd(11, 99);
            y = rnd(1, 9);
        } while (x % y != 0);
        z = x / y;
        m_mathTemplate = QStringLiteral("%1:%2=q").arg(x).arg(y);
        m_mathAnswer = QString::number(z);
    } else if (p1 == QStringLiteral("x+y+z=?")) {
        x = single ? rnd(0, 9) : rnd(11, 99);
        y = rnd(0, 9);
        z = rnd(0, 9);
        w = x + y + z;
        m_mathTemplate = QStringLiteral("%1+%2+%3=q").arg(x).arg(y).arg(z);
        m_mathAnswer = QString::number(w);
    } else if (p1 == QStringLiteral("x+y-z=?")) {
        do {
            x = single ? rnd(0, 9) : rnd(11, 99);
            y = rnd(0, 9);
            z = rnd(0, 9);
            w = x + y - z;
        } while (w < 0);
        m_mathTemplate = QStringLiteral("%1+%2-%3=q").arg(x).arg(y).arg(z);
        m_mathAnswer = QString::number(w);
    } else { // x?y=z — отсутствующий знак
        const int act = rnd(1, 4);
        QString op;
        if (act == 1) {
            x = single ? rnd(0, 9) : rnd(11, 99);
            y = rnd(0, 9);
            z = x + y;
            op = QStringLiteral("+");
        } else if (act == 2) {
            do {
                x = single ? rnd(0, 9) : rnd(11, 99);
                y = rnd(0, 9);
                z = x - y;
            } while (z < 0);
            op = QStringLiteral("-");
        } else if (act == 3) {
            x = single ? rnd(0, 9) : rnd(11, 99);
            y = rnd(0, 9);
            z = x * y;
            op = QStringLiteral("x");
        } else {
            do {
                x = rnd(1, 9);
                y = rnd(1, 9);
            } while (x % y != 0);
            z = x / y;
            op = QStringLiteral(":");
        }
        m_mathTemplate = QStringLiteral("%1q%2=%3").arg(x).arg(y).arg(z);
        m_mathAnswer = op;
    }
}

void MPicturesEngine::build715() {
    if (m_mathTemplate.isEmpty() || m_mathAnswer.isEmpty()) {
        generate715();
    }
    layout715();
}

void MPicturesEngine::layout715() {
    const bool signMode = (p1 == QStringLiteral("x?y=z"));
    const QString titleText = signMode ? QStringLiteral("Введите отсутствующий математический знак")
                                       : QStringLiteral("Введите правильный ответ");

    // Рамка ответа: крупнее, полный прямоугольник со всеми границами
    const int enterScale = 75; // было 45 — крупнее, границы сверху/снизу/слева/справа из enter.png

    const int title = addSprite();
    sprites[title].setText(titleText, 28, Qt::black);
    sprites[title].setCenterX(1920);
    sprites[title].y = 140;
    sprites[title].name = QStringLiteral("txt");

    // ---- Экран специалиста: полный пример с ответом ----
    QString docExpr;
    for (QChar ch : m_mathTemplate) {
        docExpr += (ch == QLatin1Char('q')) ? m_mathAnswer : QString(ch);
    }
    // Показать «x» как знак умножения у врача, если ответ x
    const int docEq = addSprite();
    sprites[docEq].setText(docExpr, 44, Qt::black);
    sprites[docEq].setCenterX(1920);
    sprites[docEq].y = 280;
    sprites[docEq].doctorOnly = true;
    sprites[docEq].name = QStringLiteral("docExpr");

    const int docCap = addSprite();
    sprites[docCap].setText(QStringLiteral("Ответ пациента"), 28, Qt::black);
    sprites[docCap].y = 420;
    sprites[docCap].doctorOnly = true;
    sprites[docCap].name = QStringLiteral("docCap");

    const int docBox = addSprite();
    sprites[docBox].setImage(ExAssets::exnPath(QStringLiteral("7.1.5/enter.png")), enterScale);
    sprites[docBox].y = 400;
    sprites[docBox].doctorOnly = true;
    sprites[docBox].name = QStringLiteral("docEnter");

    sprites[docCap].x = (1920 - (sprites[docCap].w + 24 + sprites[docBox].w)) / 2;
    sprites[docBox].x = sprites[docCap].x + sprites[docCap].w + 24;

    // ---- Экран пациента: пример с полем «q» ----
    const int patY = 280;
    int px = 0;
    QVector<int> patParts;
    int enterH = 90;
    for (QChar ch : m_mathTemplate) {
        const int i = addSprite();
        if (ch == QLatin1Char('q')) {
            sprites[i].setImage(ExAssets::exnPath(QStringLiteral("7.1.5/enter.png")), enterScale);
            sprites[i].name = QStringLiteral("enter");
            sprites[i].y = patY;
            enterH = sprites[i].h;
        } else {
            sprites[i].setText(QString(ch), 40, Qt::black);
            sprites[i].name = QStringLiteral("patTok");
            sprites[i].y = patY;
        }
        sprites[i].patientOnly = true;
        patParts.append(i);
        px += sprites[i].w;
    }
    for (int i : patParts) {
        if (sprites[i].name != QLatin1String("enter")) {
            sprites[i].y = patY + (enterH - sprites[i].h) / 2;
        }
    }
    const int clean = addSprite();
    sprites[clean].setText(QStringLiteral("Очистить поле"), 22, Qt::black);
    sprites[clean].patientOnly = true;
    sprites[clean].name = QStringLiteral("clean");
    sprites[clean].y = patY + (enterH - sprites[clean].h) / 2;
    const int rowW = px + 50 + sprites[clean].w;
    int x0 = (1920 - rowW) / 2;
    for (int i : patParts) {
        sprites[i].x = x0;
        x0 += sprites[i].w;
    }
    sprites[clean].x = x0 + 50;
    sprites[clean].visible = !m_mathRevealed;

    // Ввод поверх поля enter (пациент) и docEnter (врач)
    refresh715Input();

    // Клавиатура
    if (!m_mathRevealed) {
        if (!signMode) {
            const QStringList digits = {QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3"),
                                        QStringLiteral("4"), QStringLiteral("5"), QStringLiteral("6"),
                                        QStringLiteral("7"), QStringLiteral("8"), QStringLiteral("9"),
                                        QStringLiteral("0")};
            int total = 0;
            QVector<int> keys;
            for (const QString &d : digits) {
                const int ki = addSprite();
                sprites[ki].setImage(ExAssets::exnPath(QStringLiteral("7.1.5/") + d + QStringLiteral(".png")), 80);
                sprites[ki].y = 550;
                sprites[ki].name = QStringLiteral("answer");
                sprites[ki].name2 = d;
                sprites[ki].patientOnly = true;
                keys.append(ki);
                total += sprites[ki].w;
            }
            int kx = (1920 - total) / 2;
            for (int ki : keys) {
                sprites[ki].x = kx;
                kx += sprites[ki].w;
            }
        } else {
            static const char *ops[] = {"+", "-", "x", ":"};
            int total = 0;
            QVector<int> keys;
            for (const char *op : ops) {
                const QString opCh = QString::fromLatin1(op);
                const QString file =
                    (opCh == QLatin1String(":")) ? QStringLiteral("r.png") : (opCh + QStringLiteral(".png"));
                const int ki = addSprite();
                sprites[ki].setImage(ExAssets::exnPath(QStringLiteral("7.1.5/") + file), 80);
                sprites[ki].y = 550;
                sprites[ki].name = QStringLiteral("answer");
                sprites[ki].name2 = opCh;
                sprites[ki].patientOnly = true;
                keys.append(ki);
                total += sprites[ki].w + 50;
            }
            total -= 50;
            int kx = (1920 - total) / 2;
            for (int ki : keys) {
                sprites[ki].x = kx;
                kx += sprites[ki].w + 50;
            }
        }
    }

    if (!m_mathRevealed) {
        addDoneButton(1250, 735);
        sprites.last().patientOnly = true;
    }
}

void MPicturesEngine::refresh715Input() {
    // Удалить прежние оверлеи ввода
    for (int i = sprites.size() - 1; i >= 0; --i) {
        if (sprites[i].name == QLatin1String("uanswer") || sprites[i].name == QLatin1String("uenter")) {
            sprites.removeAt(i);
        }
    }
    if (m_mathInput.isEmpty()) {
        return;
    }
    const int enter = indexByName(QStringLiteral("enter"));
    if (enter >= 0) {
        const int ui = addSprite();
        sprites[ui].setText(m_mathInput, 40, Qt::black);
        sprites[ui].x = sprites[enter].x + (sprites[enter].w - sprites[ui].w) / 2;
        sprites[ui].y = sprites[enter].y + (sprites[enter].h - sprites[ui].h) / 2;
        sprites[ui].name = QStringLiteral("uanswer");
        sprites[ui].patientOnly = true;
        if (m_mathRevealed) {
            // цвет рамки уже на enter
        }
    }
    const int docEnter = indexByName(QStringLiteral("docEnter"));
    if (docEnter >= 0) {
        const int ui = addSprite();
        sprites[ui].setText(m_mathInput, 40, Qt::black);
        sprites[ui].x = sprites[docEnter].x + (sprites[docEnter].w - sprites[ui].w) / 2;
        sprites[ui].y = sprites[docEnter].y + (sprites[docEnter].h - sprites[ui].h) / 2 + 5;
        sprites[ui].name = QStringLiteral("uenter");
        sprites[ui].doctorOnly = true;
    }
}

void MPicturesEngine::finish715(bool wrong) {
    m_mathRevealed = true;
    const int enter = indexByName(QStringLiteral("enter"));
    const int docEnter = indexByName(QStringLiteral("docEnter"));
    if (enter >= 0) {
        sprites[enter].green = !wrong;
        sprites[enter].red = wrong;
    }
    if (docEnter >= 0) {
        sprites[docEnter].green = !wrong;
        sprites[docEnter].red = wrong;
    }
    // Скрыть клавиатуру и «Очистить поле»
    for (ExSprite &s : sprites) {
        if (s.name == QLatin1String("answer") || s.name == QLatin1String("clean")) {
            s.visible = false;
        }
    }
    if (wrong && p1 != QStringLiteral("x?y=z")) {
        const int hint = addSprite();
        sprites[hint].setText(QStringLiteral("Правильный ответ «%1»").arg(m_mathAnswer), 28, Qt::black);
        sprites[hint].setCenterX(1920);
        sprites[hint].y = 500;
        sprites[hint].name = QStringLiteral("rightHint");
    }
    if (wrong && p1 == QStringLiteral("x?y=z")) {
        // Подсветить верный знак на клавиатуре зелёным (если ещё в сцене — пересоберём видимыми)
        for (ExSprite &s : sprites) {
            if (s.name == QLatin1String("answer")) {
                s.visible = true;
                s.green = (s.name2 == m_mathAnswer);
                s.red = false;
            }
        }
    }
    finishDone(wrong);
}

void MPicturesEngine::settle715() {
    if (runtime != QLatin1String("7.1.5") || block) {
        return;
    }
    if (m_mathInput.isEmpty()) {
        return;
    }
    emit resultRecorded(true);
    block = true;
}

void MPicturesEngine::reset715Problem() {
    // То же задание: не очищаем template/answer — только ввод и блок
    settle715();
    m_mathInput.clear();
    m_mathRevealed = false;
    block = false;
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

// 7.1.8: образец справа, часы слева; координаты пациента абсолютные (без pc/*100/70).
void MPicturesEngine::build718() {
    const QStringList lines = ExAssets::readLines(ExAssets::exnPath(QStringLiteral("7.1.8/data.txt")));
    const int ex = qBound(1, currentEx, lines.size());
    if (lines.isEmpty()) {
        return;
    }
    m_clockAnswer = lines.at(ex - 1).trimmed();
    m_clockHand = QStringLiteral("hour"); // по умолчанию часовая
    const QString base = QStringLiteral("7.1.8/");
    const int S = 80; // smaller пациента
    auto sc = [S](int v) { return v * S / 100; };

    const int title = addSprite();
    sprites[title].setText(QStringLiteral("Установите время на часах слева, как на часах справа"), 32, Qt::black);
    sprites[title].setCenterX(1920);
    sprites[title].y = 70;
    sprites[title].name = QStringLiteral("txt");

    // Два циферблата равномерно по горизонтали
    const int clockSz = sc(600);
    const int gap = 120;
    const int rowW = clockSz * 2 + gap;
    const int xL = (1920 - rowW) / 2;
    const int xR = xL + clockSz + gap;
    const int yC = 200;

    const QString samplePng =
        base + QString::number(ex) + QStringLiteral(". ") + m_clockAnswer + QStringLiteral(".png");
    const int sample = addSprite();
    sprites[sample].setImage(ExAssets::exnPath(samplePng), S);
    sprites[sample].x = xR;
    sprites[sample].y = yC;
    sprites[sample].name = QStringLiteral("sample");

    const int clock = addSprite();
    sprites[clock].setImage(ExAssets::exnPath(base + QStringLiteral("clock2.png")), S);
    QPixmap docFace = ExAssets::pixmap(ExAssets::exnPath(base + QStringLiteral("clock1.png")));
    if (!docFace.isNull()) {
        sprites[clock].doctorPix = docFace.scaled(clockSz, clockSz, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    sprites[clock].x = xL;
    sprites[clock].y = yC;
    sprites[clock].name = QStringLiteral("clock");

    // Стрелки: смещения как в i7.1.8 относительно левого верхнего угла циферблата
    const int mHand = addSprite();
    sprites[mHand].setImage(ExAssets::exnPath(base + QStringLiteral("marray.png")), S);
    sprites[mHand].x = xL + sc(277);
    sprites[mHand].y = yC + sc(301);
    sprites[mHand].name = QStringLiteral("marray");
    sprites[mHand].pivotX = xL + sc(295);
    sprites[mHand].pivotY = yC + sc(304);

    const int hHand = addSprite();
    sprites[hHand].setImage(ExAssets::exnPath(base + QStringLiteral("harray.png")), S);
    sprites[hHand].x = xL + sc(300);
    sprites[hHand].y = yC + sc(283);
    sprites[hHand].name = QStringLiteral("harray");
    sprites[hHand].pivotX = xL + sc(295);
    sprites[hHand].pivotY = yC + sc(304);

    // Кнопки поворота — по бокам левых часов (только пациент)
    const int bleft = addSprite();
    sprites[bleft].setImage(ExAssets::exnPath(base + QStringLiteral("left.png")), 100);
    sprites[bleft].x = xL - sprites[bleft].w - 16;
    sprites[bleft].y = yC + (clockSz - sprites[bleft].h) / 2;
    sprites[bleft].name = QStringLiteral("bleft");
    sprites[bleft].patientOnly = true;

    const int bright = addSprite();
    sprites[bright].setImage(ExAssets::exnPath(base + QStringLiteral("right.png")), 100);
    sprites[bright].x = xL + clockSz + 16;
    sprites[bright].y = yC + (clockSz - sprites[bright].h) / 2;
    sprites[bright].name = QStringLiteral("bright");
    sprites[bright].patientOnly = true;

    // Образец правее на ширину кнопки поворота (чтобы не пересекался с bright)
    sprites[sample].x = xR + sprites[bright].w;

    // Часовая слева (выбрана), минутная справа
    const int bhour = addSprite();
    sprites[bhour].setImage(ExAssets::exnPath(base + QStringLiteral("hon.png")), 100);
    sprites[bhour].name = QStringLiteral("bhour");
    sprites[bhour].patientOnly = true;

    const int bmin = addSprite();
    sprites[bmin].setImage(ExAssets::exnPath(base + QStringLiteral("moff.png")), 100);
    sprites[bmin].name = QStringLiteral("bmin");
    sprites[bmin].patientOnly = true;

    const int togglesW = sprites[bhour].w + sprites[bmin].w;
    sprites[bhour].x = xL + (clockSz - togglesW) / 2;
    sprites[bhour].y = yC + clockSz + 24;
    sprites[bmin].x = sprites[bhour].x + sprites[bhour].w;
    sprites[bmin].y = sprites[bhour].y;

    addDoneButton(1540, 835);
    sprites.last().patientOnly = true;

    setClockTime(QStringLiteral("13_10"));
}

// 7.1.7: одна наложенная картинка; p1=уровень 1..3, p3=« Подсказка» или пусто.
void MPicturesEngine::build717() {
    // Файлы: «1.1 .png» (пробел) или «1.1 Подсказка.png» — как d7.1.7 param2.
    const int level = qBound(1, p1.toInt() > 0 ? p1.toInt() : 1, 3);
    const int ex = qBound(1, currentEx, 9);
    QString hint = p3;
    if (hint.isEmpty()) {
        hint = QStringLiteral(" ");
    }
    const QString path =
        ExAssets::exnPath(QStringLiteral("7.1.7/%1/%1.%2%3.png").arg(level).arg(ex).arg(hint));
    const int i = addSprite();
    sprites[i].setImage(path, 100);
    if (sprites[i].pix.isNull()) {
        // запасной путь без лишнего пробела
        sprites[i].setImage(
            ExAssets::exnPath(QStringLiteral("7.1.7/%1/%1.%2.png").arg(level).arg(ex)), 100);
    }
    if (!sprites[i].pix.isNull()) {
        sprites[i].w = sprites[i].pix.width();
        sprites[i].h = sprites[i].pix.height();
    }
    sprites[i].x = (1920 - sprites[i].w) / 2;
    sprites[i].y = 80;
    sprites[i].name = QStringLiteral("pic");
}

// 7.1.9: вертикальный текст; p1 = down|up. У врача сверху — полная фраза по горизонтали.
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
    const QString fullText = parts[0].trimmed();
    const QStringList wordsDown = fullText.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    const QStringList wordsUp = parts[1].trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    const QStringList &words = down ? wordsDown : wordsUp;

    // Полный текст по горизонтали — только у специалиста
    const int docTitle = addSprite();
    sprites[docTitle].setText(fullText, 28, Qt::black);
    sprites[docTitle].setCenterX(1920);
    sprites[docTitle].y = 60;
    sprites[docTitle].doctorOnly = true;
    sprites[docTitle].name = QStringLiteral("full");

    const int colStep = 100;
    const int letterStep = 70;
    const int fontSz = 70;
    const int startY = 200;

    // Сначала измерим ширину блока колонок
    int blockW = 0;
    if (!words.isEmpty()) {
        blockW = words.size() * colStep;
    }
    const QString arrowFile = down ? QStringLiteral("adown.png") : QStringLiteral("aup.png");
    QPixmap arrowPm = ExAssets::pixmap(ExAssets::exnPath(QStringLiteral("7.1.9/") + arrowFile));
    const int arrowW = arrowPm.isNull() ? 52 : arrowPm.width();
    const int gapArrow = 40;
    const int totalW = arrowW + gapArrow + blockW;
    const int x0 = (1920 - totalW) / 2;

    const int ar = addSprite();
    sprites[ar].setImage(ExAssets::exnPath(QStringLiteral("7.1.9/") + arrowFile), 100);
    sprites[ar].x = x0;
    sprites[ar].y = startY + 80;
    sprites[ar].name = QStringLiteral("arrow");

    int colX = x0 + arrowW + gapArrow;
    for (int wi = 0; wi < words.size(); ++wi) {
        const QString &w = words.at(wi);
        int y = startY;
        for (QChar ch : w) {
            const int i = addSprite();
            sprites[i].setText(QString(ch), fontSz, Qt::black);
            sprites[i].x = colX + (colStep - sprites[i].w) / 2;
            sprites[i].y = y;
            sprites[i].name = QStringLiteral("ch");
            y += letterStep;
        }
        colX += colStep;
    }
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
                // минуты: учесть переход через 60
                double dm = std::abs(tgt[1].toDouble() - cur[1].toDouble());
                if (dm > 30) {
                    dm = 60 - dm;
                }
                double dh = std::abs(th - ch);
                if (dh > 6) {
                    dh = 12 - dh;
                }
                const bool ok = dh < 0.3 && dm < 0.3;
                const int ci = indexByName(QStringLiteral("clock"));
                if (ci >= 0) {
                    sprites[ci].green = ok;
                    sprites[ci].red = !ok;
                }
                finishDone(!ok);
            }
            return;
        }
    }
    if (runtime == QLatin1String("7.1.5") && mv >= 0 && mv < sprites.size() && !block) {
        const QString &nm = sprites[mv].name;
        if (nm == QLatin1String("clean")) {
            m_mathInput.clear();
            refresh715Input();
            emit changed();
            return;
        }
        if (nm == QLatin1String("answer") && sprites[mv].visible) {
            const bool signMode = (p1 == QStringLiteral("x?y=z"));
            if (signMode) {
                m_mathInput = sprites[mv].name2; // замена знака
            } else {
                const int maxLen = 3;
                if (m_mathInput.size() < maxLen) {
                    m_mathInput += sprites[mv].name2;
                }
            }
            refresh715Input();
            emit changed();
            return;
        }
        if (nm == QLatin1String(kDoneName) && !m_mathInput.isEmpty()) {
            const bool ok = (m_mathInput == m_mathAnswer);
            finish715(!ok);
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
        // Совпадение: заменить на «… копия*.png» (если файл есть)
        const int level = qBound(1, currentEx, 3);
        QDir levelDir(ExAssets::exnPath(QStringLiteral("7.1.3/%1").arg(level)));
        const QStringList levelFiles =
            levelDir.entryList(QStringList() << QStringLiteral("*.png"), QDir::Files, QDir::Name);
        auto findCopy = [&](const QString &stem) -> QString {
            const QString exact = levelDir.absoluteFilePath(stem + QStringLiteral(" копия.png"));
            if (QFileInfo::exists(exact)) {
                return exact;
            }
            const QString prefix = stem + QStringLiteral(" копия");
            for (const QString &f : levelFiles) {
                if (f.startsWith(prefix)) {
                    return levelDir.absoluteFilePath(f);
                }
            }
            return {};
        };
        auto applyCopy = [&](ExSprite &sp) {
            const QString copyPath = findCopy(sp.name);
            if (!copyPath.isEmpty()) {
                const int ox = sp.x;
                const int oy = sp.y;
                const int ow = sp.w;
                const int oh = sp.h;
                sp.setImage(copyPath, 100);
                if (!sp.pix.isNull()) {
                    sp.x = ox + (ow - sp.w) / 2;
                    sp.y = oy + (oh - sp.h) / 2;
                }
            }
            sp.border = false;
            sp.green = true;
            sp.name = QStringLiteral("ok");
        };
        applyCopy(a);
        applyCopy(s);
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
            // Как в оригинале / 7.1.3: цифры остаются, подменяется «… зеленый.png» (папки 1/1s без арабских).
            const int picScale = 100;
            auto paintGreen = [&](ExSprite &sp) {
                const QString path =
                    ExAssets::exnPath(QStringLiteral("7.1.4/%1/%2 зеленый.png").arg(sp.name2, sp.name));
                const int ox = sp.x;
                const int oy = sp.y;
                const int ow = sp.w;
                const int oh = sp.h;
                sp.setImage(path, picScale);
                if (!sp.pix.isNull()) {
                    sp.doctorPix = sp.pix;
                    sp.x = ox + (ow - sp.w) / 2;
                    sp.y = oy + (oh - sp.h) / 2;
                }
                sp.border = false;
                sp.name = QStringLiteral("ok");
            };
            paintGreen(a);
            paintGreen(s);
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
