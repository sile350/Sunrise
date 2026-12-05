#include "movewordsengine.h"

#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QMessageBox>
#include <QRandomGenerator>
#include <algorithm>

namespace {

const char *k211Sentences[] = {
    "птицы петь после переставали полуночи",
    "сосед помочь припарковать меня машину попросил",
    "на обещали завтра погоду хорошую",
    "на обещали завтра погоду хорошую",
    "птицы осень на юг каждую улетают",
    "изменилась нового директора в лучшую сторону обстановка с приходом",
    "деревьях на листочки весной каждой распускаются",
    "квакают в ночью лягушки пруду громко",
    "маленького мне папа щенка пушистого купил",
    "каждую в друзья играют пятницу футбол",
    "центре большом с гулял в друзьями я",
    "палатку и пришли лес развели туристы разбили в костер",
    "платформе гудок подъезжая длинный к дал поезд",
    "всех к приготовила столу и обед позвала мама",
    "в укрыла зима и снежным пришла одеялом городе улицы",
    "открыл с работы и двери пришёл своим папа ключом"};

// По одной строке из каждого списка по кругу: случайной (2.1.2 «Смешанные») или по порядку (3.2.3 «Смешанные»).
QStringList interleave(const QList<QStringList> &lists, bool randomPick) {
    QList<QStringList> src = lists;
    QStringList out;
    bool any = true;
    while (any) {
        any = false;
        for (QStringList &l : src) {
            if (!l.isEmpty()) {
                const int k = randomPick ? int(QRandomGenerator::global()->bounded(l.size())) : 0;
                out.append(l.takeAt(k));
                any = true;
            }
        }
    }
    return out;
}

int leadingNumber(const QString &s, int *digits) {
    int n = 0;
    int d = 0;
    while (d < s.size() && s[d].isDigit()) {
        n = n * 10 + s[d].digitValue();
        ++d;
    }
    *digits = d;
    return n;
}

} // namespace

QString MovewordsEngine::dataPath(const QString &file) const {
    return ExAssets::exnPath(runtime + QLatin1Char('/') + file);
}

int MovewordsEngine::addText(const QString &text, int x, int y, int fontSize, const QColor &c, const QString &name,
                             bool movable, int scale, int extraPadX) {
    const int i = addSprite();
    sprites[i].setText(text, fontSize, c, scale, false, extraPadX);
    sprites[i].x = x;
    sprites[i].y = y;
    sprites[i].name = name;
    sprites[i].movable = movable;
    return i;
}

int MovewordsEngine::addImage(const QString &path, int x, int y, const QString &name, int scale) {
    const int i = addSprite();
    sprites[i].setImage(path, scale);
    sprites[i].x = x;
    sprites[i].y = y;
    sprites[i].name = name;
    return i;
}

void MovewordsEngine::centerDoc(int idx, int scale, int docWidth, int extra) {
    const int docW = sprites[idx].w * scale / 100;
    const int docX = (docWidth - docW) / 2;
    sprites[idx].x = docX * 100 / scale + extra;
}

void MovewordsEngine::snapshotHome() {
    m_home.resize(sprites.size());
    for (int i = 0; i < sprites.size(); ++i) {
        m_home[i] = QPoint(sprites[i].x, sprites[i].y);
    }
}

QStringList MovewordsEngine::wordList() const {
    auto &self = const_cast<MovewordsEngine &>(*this);
    const QString key = runtime + QLatin1Char('|') + p1 + QLatin1Char('|') + p2 + QLatin1Char('|') + QString::number(dataNumber);
    if (runtime == QLatin1String("2.1.2") && p1 == QStringLiteral("Смешанные")) {
        if (m_cacheKey != key) {
            self.m_cache = interleave({ExAssets::readLines(dataPath(QStringLiteral("gs.txt"))),
                                       ExAssets::readLines(dataPath(QStringLiteral("ss.txt")))},
                                      true);
            self.m_cacheKey = key;
        }
        return m_cache;
    }
    if (runtime == QLatin1String("3.2.3") && p2 == QStringLiteral("Смешанные")) {
        if (m_cacheKey != key) {
            self.m_cache = interleave({ExAssets::readLines(dataPath(QStringLiteral("s.txt"))),
                                       ExAssets::readLines(dataPath(QStringLiteral("p.txt"))),
                                       ExAssets::readLines(dataPath(QStringLiteral("n.txt"))),
                                       ExAssets::readLines(dataPath(QStringLiteral("g.txt")))},
                                      false);
            self.m_cacheKey = key;
        }
        return m_cache;
    }
    QString file;
    if (runtime == QLatin1String("1.2.2")) {
        if (p2 == QStringLiteral("Ожидаемые слова")) {
            file = QStringLiteral("os.txt");
        } else if (p2 == QStringLiteral("Устойчивые выражения")) {
            file = QStringLiteral("uv.txt");
        } else {
            file = QStringLiteral("posl.txt");
        }
    } else if (runtime == QLatin1String("2.1.2")) {
        file = p1 == QStringLiteral("Два существительных") ? QStringLiteral("ss.txt") : QStringLiteral("gs.txt");
    } else if (runtime == QLatin1String("2.1.3")) {
        file = QStringLiteral("file.txt");
    } else if (runtime == QLatin1String("3.1.2")) {
        file = QStringLiteral("data") + QString::number(dataNumber) + QStringLiteral(".txt");
    } else if (runtime == QLatin1String("3.2.3")) {
        if (p2 == QStringLiteral("Глаголы")) {
            file = QStringLiteral("g.txt");
        } else if (p2 == QStringLiteral("Прилагательные")) {
            file = QStringLiteral("p.txt");
        } else if (p2 == QStringLiteral("Наречия")) {
            file = QStringLiteral("n.txt");
        } else {
            file = QStringLiteral("s.txt");
        }
    } else {
        file = QStringLiteral("data.txt");
    }
    QStringList lines = ExAssets::readLines(dataPath(file));
    lines.removeAll(QString());
    return lines;
}

int MovewordsEngine::recordCount() const {
    // 5.1.5: currentEx 1..64 (обложка стартует с 22; next при 65 возвращает 1). 65 и 66 не показываются.
    if (runtime == QLatin1String("5.1.5")) {
        return 64;
    }
    if (runtime == QLatin1String("5.2.2") && p1 == QLatin1String("2")) {
        QStringList lines = ExAssets::readLines(dataPath(QStringLiteral("data2.txt")));
        lines.removeAll(QString());
        return lines.size();
    }
    if (runtime == QLatin1String("6.1.2")) {
        return 30; // currentEx = 1,3,5,...,59
    }
    if (runtime == QLatin1String("6.1.4") || runtime == QLatin1String("7.1.2")) {
        return 30;
    }
    if (runtime == QLatin1String("7.1.1")) {
        return 20;
    }
    return wordList().size();
}

void MovewordsEngine::rebuild(bool resetState) {
    clear();
    block = false;
    m_mem = -1;
    m_mem2 = -1;
    const QString keepAnswer = (!resetState && runtime == QLatin1String("7.1.1")) ? answer711 : QString();
    const int keepPhase = (!resetState && runtime == QLatin1String("7.1.1")) ? phase711 : 0;
    const bool keepTouched = (!resetState && runtime == QLatin1String("7.1.1")) ? touched711 : false;
    if (resetState || runtime != QLatin1String("7.1.1")) {
        m_answer.clear();
        if (resetState) {
            answer711.clear();
            phase711 = 0;
            touched711 = false;
        }
    } else {
        m_answer = keepAnswer;
        phase711 = keepPhase;
        touched711 = keepTouched;
    }
    // m_answer также используется в 5.x — ниже при необходимости перезаписывается build*
    m_home.clear();
    doctorHint.clear();
    taskText.clear();
    explanationText.clear();
    m_sortAlt = false;
    for (int &v : m_slotLetter) {
        v = -1;
    }
    // uprSpace 5.1.5: BackColor 245; остальные движки — 249
    // Единый фон с экраном пациента (без серой «подложки» и полос по бокам).
    background = QColor(249, 249, 249);
    m_hostApplied = false;
    m_lineMax = 0;
    m_sortLeft = 0;
    m_sortY = 0;
    m_slotsY.clear();
    if (resetState) {
        explainOn = false;
        memIndex1 = -1;
        memIndex2 = -1;
        podShown = false;
    }
    // Смещения хоста из uprSpace.initEx (Left/Top) + внутренний pictureBox movewords (3,21),
    // у 2.2.6/3.1.x/3.2.x pictureBox1.Top = 0.
    struct HostOff { const char *rt; int left; int top; int pbTop; };
    static const HostOff offs[] = {
        {"1.2.2", 430, 100, 21}, {"2.1.1", 210, 90, 21}, {"2.1.2", 470, 100, 21}, {"2.1.3", 100, 110, 21},
        {"2.1.4", 300, 500, 21}, {"2.2.3", 215, -30, 21}, {"2.2.4", 250, 0, 21}, {"2.2.6", 0, -70, 0},
        {"3.1.1", 500, 100, 0},  {"3.1.2", 300, 150, 0},  {"3.2.3", 300, 100, 0}, {"3.2.4", 380, 200, 0},
        {"5.1.5", 0, 0, 0}, {"5.2.1", 0, 0, 0},
        // 6.1.2/3: смещения экрана пациента (uprSpace), не Top обложки врача
        {"6.1.2", 300, 100, 21}, {"6.1.3", 80, 30, 21}, {"6.1.4", 0, 0, 0},
        {"7.1.1", 0, 0, 0}, {"7.1.2", 0, 0, 0}, {"7.2.1", 0, 0, 0}};
    m_hx = 3;
    m_hy = 21;
    if (runtime == QLatin1String("2.2.5")) {
        const bool graphic = p1 == QStringLiteral("Графические задания");
        m_hx += 0;
        m_hy = (graphic ? 0 : 200) + 21;
    } else if (runtime == QLatin1String("5.2.2")) {
        // uprSpace: p1 "1" Top=100, pictureBox Left=3 Top=0; p1 "2" Top=-100, pictureBox Left=0 Top=0.
        const bool mode2 = p1 == QLatin1String("2");
        m_hx = mode2 ? 0 : 3;
        m_hy = mode2 ? -100 : 100;
    } else {
        for (const HostOff &o : offs) {
            if (runtime == QLatin1String(o.rt)) {
                m_hx = o.left + 3;
                m_hy = o.top + o.pbTop;
            }
        }
    }
    if (runtime == QLatin1String("1.2.2")) build122();
    else if (runtime == QLatin1String("2.1.1")) build211();
    else if (runtime == QLatin1String("2.1.2")) build212();
    else if (runtime == QLatin1String("2.1.3")) build213();
    else if (runtime == QLatin1String("2.1.4")) build214();
    else if (runtime == QLatin1String("2.2.3")) build223();
    else if (runtime == QLatin1String("2.2.4")) build224();
    else if (runtime == QLatin1String("2.2.5")) build225();
    else if (runtime == QLatin1String("2.2.6")) build226();
    else if (runtime == QLatin1String("3.1.1")) build311();
    else if (runtime == QLatin1String("3.1.2")) build312();
    else if (runtime == QLatin1String("3.2.3")) build323();
    else if (runtime == QLatin1String("3.2.4")) build324();
    else if (runtime == QLatin1String("5.1.5")) build515();
    else if (runtime == QLatin1String("5.2.1")) build521();
    else if (runtime == QLatin1String("5.2.2")) build522();
    else if (runtime == QLatin1String("6.1.2")) build612();
    else if (runtime == QLatin1String("6.1.3")) build613();
    else if (runtime == QLatin1String("6.1.4")) build614();
    else if (runtime == QLatin1String("7.1.1")) build711();
    else if (runtime == QLatin1String("7.1.2")) build712();
    else if (runtime == QLatin1String("7.2.1")) build721();
    applyHost();
    addAbsolute();
    snapshotHome();
    emit changed();
}

void MovewordsEngine::applyHost() {
    for (ExSprite &s : sprites) {
        s.x += m_hx;
        s.y += m_hy;
        if (s.patientY >= 0) {
            s.patientY += m_hy;
        }
    }
    m_lineMax += m_hy;
    m_sortLeft += m_hx;
    m_sortY += m_hy;
    for (qreal &y : m_slotsY) {
        y += m_hy;
    }
    m_hostApplied = true;
}

// Элементы, которые в оригинале лежат на форме пациента (uprSpace), а не в pictureBox движка.
void MovewordsEngine::addAbsolute() {
    if (runtime == QLatin1String("2.2.5") && p1 != QStringLiteral("Графические задания")) {
        // ltext: (1920-800)/2, 150, 800x200, Arial 18, FixedSingle
        const int t = addSprite();
        sprites[t].setBox(taskText, 800, 200, 18);
        sprites[t].x = (1920 - 800) / 2;
        sprites[t].y = 150;
        sprites[t].name = QStringLiteral("task");
        sprites[t].patientOnly = true;
        // lob2 «Объяснения:» (Top 750) и lob (Top 800) — по кнопке bob
        QFont f(QStringLiteral("Arial"));
        f.setBold(true);
        f.setPixelSize(24);
        const QString cap = QStringLiteral("Объяснения:");
        const int cw = QFontMetrics(f).horizontalAdvance(cap) + 8;
        const int c = addSprite();
        sprites[c].setBox(cap, cw, 32, 18, false, true);
        sprites[c].x = (1920 - cw) / 2;
        sprites[c].y = 750;
        sprites[c].name = QStringLiteral("lob2");
        sprites[c].patientOnly = true;
        sprites[c].visible = explainOn;
        const int e = addSprite();
        sprites[e].setBox(explanationText, 800, 200, 18);
        sprites[e].x = (1920 - 800) / 2;
        sprites[e].y = 800;
        sprites[e].name = QStringLiteral("lob");
        sprites[e].patientOnly = true;
        sprites[e].visible = explainOn;
    }
    if (runtime == QLatin1String("2.1.4") && showExamples) {
        // Обложки\examples (Left 410, Top 10): метки Arial 24 в (28,77/135/193/251/304), «Примеры» в (290,15)
        static const QStringList labels = {
            QStringLiteral("Оля пошла в кино, потому что хотела посмотреть этот фильм"),
            QStringLiteral("Оля пошла в кино, несмотря на то, что уже смотрела этот фильм"),
            QStringLiteral("Оля пошла в кино, так как хотела посмотреть этот фильм"),
            QStringLiteral("Оля пошла в кино, поэтому не успела сделать уроки"),
            QStringLiteral("Оля пошла в кино,  так что вечер удался")};
        static const QStringList keys = {QStringLiteral("потому что"), QStringLiteral("несмотря"),
                                         QStringLiteral("так как"), QStringLiteral("поэтому"), QStringLiteral("так что")};
        static const int ly[5] = {77, 135, 193, 251, 304};
        static const int pw[5] = {934, 989, 867, 801, 613};
        QString key = p1.trimmed();
        if (key.startsWith(QStringLiteral("несмотря"))) {
            key = QStringLiteral("несмотря");
        }
        const int sel = keys.indexOf(key);
        const int ex0 = 410;
        const int ey0 = 10;
        const int title = addText(QStringLiteral("Примеры"), ex0 + 290, ey0 + 15, 16);
        sprites[title].name = QStringLiteral("ex");
        for (int k = 0; k < 5; ++k) {
            if (k == sel) {
                const int i = addImage(ExAssets::exnPath(QStringLiteral("2.1.4/v%1.png").arg(k + 1)), ex0 + 28, ey0 + ly[k], QStringLiteral("ex"));
                if (!sprites[i].pix.isNull()) {
                    sprites[i].pix = sprites[i].pix.scaled(pw[k], 60);
                    sprites[i].w = pw[k];
                    sprites[i].h = 60;
                }
            } else {
                addText(labels[k], ex0 + 28, ey0 + ly[k], 24, Qt::black, QStringLiteral("ex"));
            }
        }
    }
}

void MovewordsEngine::setExplain(bool on) {
    explainOn = on;
    for (ExSprite &s : sprites) {
        if (s.name == QLatin1String("lob") || s.name == QLatin1String("lob2")) {
            s.visible = on;
        } else if (runtime == QLatin1String("2.2.5") && (s.name == QLatin1String("2") || s.name == QLatin1String("3") || s.name == QLatin1String("4"))) {
            const QString file = QStringLiteral("2.2.5/%1%2.png").arg(s.name, on ? QStringLiteral("o") : QString());
            s.setImage(ExAssets::exnPath(file));
        }
    }
    emit changed();
}

// ---------------- построители ----------------

void MovewordsEngine::build122() {
    const QStringList list = wordList();
    if (list.isEmpty()) {
        return;
    }
    const QStringList t = list[(currentEx - 1) % list.size()].split(QLatin1Char(';'));
    if (t.size() < 5) {
        return;
    }
    // Пациент: x,y = doc*100/70 (врач рисует в 80%, но делит на 70 — «растяжка» по X сохранена как в оригинале)
    const int phrase = addText(t[0], 220 * 100 / 70, 200 * 100 / 70);
    const int ans = qBound(1, t[1].toInt(), 3);
    const int otv = addText(t[1 + ans], 314 + sprites[phrase].w, 200 * 100 / 70, 26, QColor(0, 0, 255), QStringLiteral("otv"));
    sprites[otv].doctorOnly = true;
    doctorHint = t[1 + ans];
    if (p1 == QLatin1String("2")) {
        int docX = 220;
        for (int k = 0; k < 3; ++k) {
            // у пациента movable = false: вариант выбирается кликом (MouseUp), а не перетаскиванием
            const int i = addText(t[2 + k], docX * 100 / 70, 250 * 100 / 70, 26, Qt::black, QStringLiteral("otg"), false);
            docX += sprites[i].w * 80 / 100;
        }
    }
}

void MovewordsEngine::build211() {
    const int count = int(sizeof(k211Sentences) / sizeof(k211Sentences[0]));
    const QString words = QString::fromUtf8(k211Sentences[(currentEx - 1) % count]);
    addImage(ExAssets::exnPath(QStringLiteral("2.1.1/line.png")), 20, 200 * 100 / 60, QStringLiteral("line"));
    int bx = 25 * 100 / 60;
    for (const QString &w : words.split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
        const int i = addText(w, bx, 250 * 100 / 60, 26, Qt::black, QString(), true);
        bx += sprites[i].w + 10 * 100 / 60;
    }
    m_lineMax = 200 * 100 / 60;
    m_sortLeft = 100; // sortWordsLeft по умолчанию в оригинале
    m_sortY = 309;     // sortWordsY(310)-1
    m_sortGap = 10;
}

void MovewordsEngine::build212() {
    const QStringList list = wordList();
    if (list.isEmpty()) {
        return;
    }
    const QStringList t = list[(currentEx - 1) % list.size()].split(QLatin1Char(';'));
    if (t.size() < 2) {
        return;
    }
    addImage(ExAssets::exnPath(QStringLiteral("2.1.2/line.png")), 33, 293, QStringLiteral("line"));
    addText(QStringLiteral("Задание"), 200, 250, 22);
    addText(QStringLiteral("Ответ"), 650, 250, 22);
    const int a = addText(t[0], 33, 298);
    sprites[a].x = 33 + (450 - sprites[a].w) / 2;
    const int b = addText(t[1], 467, 298, 26, Qt::black, QStringLiteral("otv"));
    sprites[b].x = 467 + (450 - sprites[b].w) / 2;
    sprites[b].doctorOnly = true;
    doctorHint = t[1];
}

void MovewordsEngine::layout213() {
    clear();
    block = false;
    addImage(ExAssets::exnPath(QStringLiteral("2.1.3/line.png")), 33, 333, QStringLiteral("line"));
    int x = 33;
    for (const QString &w : m_sentence) {
        const int i = addText(w, x, 190 * 100 / 60);
        x += sprites[i].w;
    }
    x = 33;
    for (const QString &r : m_replacements) {
        int digits = 0;
        const int n = leadingNumber(r, &digits);
        const int i = addText(r.mid(digits), x, 250, 26, QColor(0, 128, 0), QStringLiteral("repl%1").arg(n));
        sprites[i].doctorOnly = true;
        x += sprites[i].w;
    }
    if (m_hostApplied) {
        for (ExSprite &s : sprites) {
            s.x += m_hx;
            s.y += m_hy;
        }
    }
    emit changed();
}

void MovewordsEngine::build213() {
    const QStringList list = wordList();
    if (list.isEmpty()) {
        return;
    }
    const QStringList t = list[(currentEx - 1) % list.size()].split(QLatin1Char(';'));
    m_sentence = t[0].split(QLatin1Char(' '), Qt::SkipEmptyParts);
    m_replacements = t.mid(1);
    layout213();
}

void MovewordsEngine::build214() {
    const QStringList list = wordList();
    if (list.isEmpty()) {
        return;
    }
    const QString base = list[(currentEx - 1) % list.size()].trimmed();
    // doctorInit d2.1.4: (70,10) -> *100/60; примеры (control examples) — см. addAbsolute()
    addText(base + p1, 70 * 100 / 60, 10 * 100 / 60);
}

void MovewordsEngine::build223() {
    const QStringList list = wordList();
    if (list.isEmpty()) {
        return;
    }
    const QStringList t = list[(currentEx - 1) % list.size()].split(QLatin1Char(';'));
    if (t.size() < 4) {
        return;
    }
    const int q = addText(t[0], 0, 250 * 100 / 60, 26);
    centerDoc(q, 60);
    const int a = addText(t[1], 230 * 100 / 60, 350 * 100 / 60, 26, Qt::black, t[3].trimmed() == QLatin1String("1") ? QStringLiteral("ot") : QStringLiteral("not"));
    const int b = addText(t[2], 630 * 100 / 60, 350 * 100 / 60, 26, Qt::black, t[3].trimmed() == QLatin1String("2") ? QStringLiteral("ot") : QStringLiteral("not"));
    Q_UNUSED(a);
    Q_UNUSED(b);
    addDoneButton(1370, 760);
}

void MovewordsEngine::build224() {
    const QStringList list = wordList();
    if (list.isEmpty()) {
        return;
    }
    const QStringList t = list[(currentEx - 1) % list.size()].split(QLatin1Char(';'));
    if (t.size() < 5) {
        return;
    }
    // doctorInit d2.2.4: все спрайты setCenter(900) при 60%, y = 200/220/300/350/400 * 100/60
    const int ln = addImage(ExAssets::exnPath(QStringLiteral("2.2.4/line.png")), 0, 200 * 100 / 60, QStringLiteral("line"));
    centerDoc(ln, 60);
    const int q = addText(t[0], 0, 220 * 100 / 60, 26);
    centerDoc(q, 60);
    const int correct = t[4].trimmed().toInt();
    static const int docY[3] = {300, 350, 400};
    for (int k = 0; k < 3; ++k) {
        const int o = addText(t[1 + k], 0, docY[k] * 100 / 60, 26, Qt::black,
                              correct == k + 1 ? QStringLiteral("ot") : QStringLiteral("not"));
        centerDoc(o, 60);
    }
    addDoneButton(1364, 774);
}

void MovewordsEngine::build225() {
    const bool graphic = p1 == QStringLiteral("Графические задания");
    if (!graphic) {
        QString st = ExAssets::readAll(ExAssets::exnPath(QStringLiteral("2.2.5/data.txt")));
        st.replace(QStringLiteral("\r\n"), QString());
        st.replace(QLatin1Char('\n'), QString());
        const QStringList tmp = st.split(QLatin1Char(';'));
        const int records = tmp.size() / 6;
        if (records <= 0) {
            return;
        }
        const int r = (currentEx - 1) % records;
        const int base = r * 6;
        taskText = tmp.value(base).trimmed();
        explanationText = tmp.value(base + 5).trimmed();
        const int correct = tmp.value(base + 4).trimmed().toInt();
        // doctorInit d2.2.5: y = 100/150/200 (60%), центр 900, +200 при переносе на экран пациента
        for (int k = 0; k < 3; ++k) {
            const int i = addText(tmp.value(base + 1 + k).trimmed(), 0, (100 + 50 * k) * 100 / 60, 26, Qt::black,
                                  correct == k + 1 ? QStringLiteral("ot") : QString());
            centerDoc(i, 60, 900, 200);
        }
        addDoneButton(1590, 455);
        return;
    }
    // Графические задания: 4 задания
    struct Pic {
        const char *file;
        int x;
        int y;
        bool correct;
    };
    const int ex = ((currentEx - 1) % 4) + 1;
    QVector<Pic> pics;
    QString main;
    // d2.2.5 «Графические задания»: у врача верный вариант с подписью «Верно» (13/211/322/43);
    // uprSpace подменяет его пациенту той же картинкой без подписи (133/21/32/433).
    static const char *patientOt[4] = {"133.png", "21.png", "32.png", "433.png"};
    switch (ex) {
    case 1:
        main = QStringLiteral("11.png");
        pics = {{"12.png", 508, 583, false}, {"13.png", 842, 583, true}, {"14.png", 1175, 583, false}};
        break;
    case 2:
        main = QStringLiteral("2.png");
        pics = {{"211.png", 383, 583, true}, {"22.png", 717, 583, false}, {"23.png", 1050, 583, false}, {"24.png", 1333, 583, false}};
        break;
    case 3:
        main = QStringLiteral("3.png");
        pics = {{"31.png", 383, 583, false}, {"322.png", 717, 583, true}, {"33.png", 1050, 583, false}, {"34.png", 1333, 583, false}};
        break;
    default:
        main = QStringLiteral("4.png");
        pics = {{"41.png", 383, 583, false}, {"42.png", 717, 583, false}, {"43.png", 1050, 583, true}};
        break;
    }
    // главная картинка: smaller=60, x=110, y=100, setCenter(900), затем *100/60 + 200
    const int mainIdx = addImage(ExAssets::exnPath(QStringLiteral("2.2.5/") + main), 0, 100 * 100 / 60,
                                 main.left(main.indexOf(QLatin1Char('.'))));
    // у врача картинка рисуется в 60%: ширина для центрирования берётся из натурального размера
    centerDoc(mainIdx, 60, 900, 200);
    for (const Pic &p : pics) {
        const QString docFile = ExAssets::exnPath(QStringLiteral("2.2.5/") + QString::fromLatin1(p.file));
        if (!p.correct) {
            addImage(docFile, p.x, p.y, QString());
            continue;
        }
        const int i = addImage(ExAssets::exnPath(QStringLiteral("2.2.5/") + QString::fromLatin1(patientOt[ex - 1])), p.x, p.y,
                               QStringLiteral("ot"));
        sprites[i].doctorPix = ExAssets::pixmap(docFile);
    }
    addDoneButton(1600, 740);
}

void MovewordsEngine::build226() {
    if (p1 == QLatin1String("3")) {
        return; // uprSpace: вместо сцены — about.rtf (PatientWindow::setRtf)
    }
    if (p1 == QLatin1String("1") || p1.isEmpty()) {
        // _226.nextz_Click: при currentEx == 5 — снова 1 (5.png не показывается)
        const int n = ((currentEx - 1) % 4) + 1;
        // doctorInit d2.2.6/1: smaller=50, x=20, y=50, setCenter(900); пациент: *100/60
        const int st = addImage(ExAssets::exnPath(QStringLiteral("2.2.6/%1.png").arg(n)), 0, 50 * 100 / 60, QStringLiteral("story"));
        centerDoc(st, 50, 900);
        sprites[st].x = ((900 - sprites[st].w * 50 / 100) / 2) * 100 / 60;
        return;
    }
    // режим 2: расставить предложения в правильном порядке
    const QStringList lines = ExAssets::readLines(ExAssets::exnPath(QStringLiteral("2.2.6/data.txt")));
    QVector<Group> groups;
    Group cur;
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty()) {
            continue;
        }
        if (line[0].isDigit()) {
            cur.order = line;
            groups.append(cur);
            cur = Group();
        } else {
            cur.words.append(line);
        }
    }
    if (groups.isEmpty()) {
        return;
    }
    const Group &g = groups[(currentEx - 1) % groups.size()];
    m_order = g.order;

    // Pre-host координаты: applyHost сдвинет на m_hx/m_hy. Рамки по центру, текст — слева в рамке.
    auto centerFrame = [&](int spriteIndex) {
        sprites[spriteIndex].x = (1920 - sprites[spriteIndex].w) / 2 - m_hx;
    };
    auto placeInFrameLeft = [&](int frameIdx, const QVector<int> &items, int padTop, int padBot, int padLeft) {
        if (items.isEmpty()) {
            return;
        }
        const int top = sprites[frameIdx].y + padTop;
        const int bot = sprites[frameIdx].y + sprites[frameIdx].h - padBot;
        const int left = sprites[frameIdx].x + padLeft;
        const int step = qMax((bot - top) / items.size(), 28);
        for (int k = 0; k < items.size(); ++k) {
            const int i = items[k];
            sprites[i].x = left;
            sprites[i].y = top + step * k;
        }
    };

    // Обе рамки 850×450: сверху — правильный порядок (только врач), снизу — задание пациента.
    const int docFrameY = 90; // ≈20 после host (m_hy=-70)
    const int docFrame = addImage(ExAssets::exnPath(QStringLiteral("2.2.6/line.png")), 0, docFrameY,
                                  QStringLiteral("upframe"), 100);
    sprites[docFrame].doctorOnly = true;
    centerFrame(docFrame);

    // Заголовок «Правильная последовательность» уже на line.png — не дублируем текстом.
    QVector<int> doctorSprites;
    {
        const QStringList order = m_order.split(QLatin1Char(';'), Qt::SkipEmptyParts);
        for (const QString &o : order) {
            const int k = o.trimmed().toInt();
            if (k < 0 || k >= g.words.size()) {
                continue;
            }
            const int i = addText(g.words[k], 0, 0, 18, Qt::black, QStringLiteral("up"), false, 100);
            sprites[i].doctorOnly = true;
            doctorSprites.append(i);
        }
    }
    placeInFrameLeft(docFrame, doctorSprites, 56, 56, 40);

    const int frameY = docFrameY + sprites[docFrame].h + 24;
    const int frame = addImage(ExAssets::exnPath(QStringLiteral("2.2.6/line2.png")), 0, frameY, QStringLiteral("rm1"), 100);
    centerFrame(frame);
    m_slotsY.clear();
    QVector<int> wordSprites;
    for (int k = 0; k < g.words.size(); ++k) {
        const int i = addText(g.words[k], 0, 0, 22, Qt::black, QString::number(k), true, 90);
        sprites[i].word = g.words[k];
        wordSprites.append(i);
    }
    placeInFrameLeft(frame, wordSprites, 72, 52, 40);
    for (int i : wordSprites) {
        m_slotsY.append(sprites[i].y);
    }
    const int done = addSprite();
    sprites[done].setImage(ExAssets::sysImage(QStringLiteral("done.png")));
    sprites[done].x = sprites[frame].x + sprites[frame].w + 90;
    sprites[done].y = frameY + sprites[frame].h - 110;
    sprites[done].name = QStringLiteral("done");

    // 21.2: на пациенте блок задания по центру по вертикали; у специалиста позиции без изменений.
    const int patTop = (1080 - sprites[frame].h) / 2 - m_hy;
    const int dy = patTop - sprites[frame].y;
    sprites[frame].patientY = sprites[frame].y + dy;
    for (int i : wordSprites) {
        sprites[i].patientY = sprites[i].y + dy;
    }
    sprites[done].patientY = sprites[done].y + dy;
}

void MovewordsEngine::build311() {
    const QStringList list = wordList();
    if (list.isEmpty()) {
        return;
    }
    const QStringList t = list[(currentEx - 1) % list.size()].split(QLatin1Char(';'));
    if (t.size() < 3) {
        return;
    }
    const int a = addText(t[0], 262, 312);
    const int pts = addText(QStringLiteral("...."), sprites[a].x + sprites[a].w, 312, 26, Qt::black, QStringLiteral("points"));
    addText(t[1], sprites[pts].x + sprites[pts].w, 312);
    int x = 262;
    for (const QString &syl : {QStringLiteral("но"), QStringLiteral("ло"), QStringLiteral("би")}) {
        const int i = addText(syl, x, 375, 26, Qt::black,
                              t[2].trimmed() == syl ? QStringLiteral("cot") : QStringLiteral("ot"));
        x += sprites[i].w + 62;
    }
    addDoneButton(1500 + 90 - 500, 600 + 150 - 100);
}

void MovewordsEngine::build312() {
    const QStringList list = wordList();
    if (list.isEmpty()) {
        return;
    }
    const QStringList t = list[(currentEx - 1) % list.size()].split(QLatin1Char(';'));
    if (t.size() < 3) {
        return;
    }
    m_order = t[2].trimmed();
    const bool support = p1 == QLatin1String("1");
    // 23.5 / 24.4: шрифт ×1.5 и шире зона захвата для сенсорного экрана.
    constexpr int kLetterFont = 52; // было 35
    constexpr int kLetterPad = 18;
    const int ram = addImage(ExAssets::exnPath(QStringLiteral("3.1.2/line%1.png").arg(dataNumber)), 120 * 100 / 80,
                             200 * 100 / 80, QStringLiteral("ram"), 130);
    int mx = 140 * 100 / 80;
    int first = -1;
    if (support) {
        const QStringList tok = t[0].split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (!tok.isEmpty()) {
            first = addText(tok[0], 140 * 100 / 80, 210 * 100 / 80, kLetterFont, Qt::black, QStringLiteral("first"), false,
                            100, kLetterPad);
        }
        for (int i = 1; i < tok.size(); ++i) {
            const int s = addText(tok[i], mx, 420, kLetterFont, Qt::black, QStringLiteral("var"), true, 100, kLetterPad);
            mx += sprites[s].w + 8;
        }
    } else {
        for (const QString &w : t[1].split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
            const int s = addText(w, mx, 420, kLetterFont, Qt::black, QStringLiteral("var"), true, 100, kLetterPad);
            mx += sprites[s].w + 8;
        }
    }
    m_lineMax = sprites[ram].y + sprites[ram].h;
    if (first >= 0) {
        m_sortLeft = sprites[first].x + sprites[first].w;
        m_sortY = sprites[first].y - 1;
        m_sortAlt = false;
    } else {
        m_sortLeft = 250;
        m_sortY = sprites[ram].y + 5;
        m_sortAlt = true;
    }
    m_sortGap = 12;
    // подсказка врачу — ответ
    doctorHint = m_order;
    const int hint = addText(m_order, 250, 180, 25, Qt::black, QStringLiteral("pd"));
    sprites[hint].doctorOnly = true;
    addDoneButton(1290, 650);
}

void MovewordsEngine::build323() {
    const QStringList list = wordList();
    if (list.isEmpty()) {
        return;
    }
    const QStringList t = list[(currentEx - 1) % list.size()].split(QLatin1Char(';'));
    if (t.size() < 3) {
        return;
    }
    const bool syn = p1 != QStringLiteral("Антонимы");
    // doctorInit d3.2.3: line и подпись — setCenter(900) при 70%, пациент *100/70
    const int ram = addImage(ExAssets::exnPath(QStringLiteral("3.2.2/line.png")), 200 * 100 / 70, 240 * 100 / 70, QStringLiteral("ram"));
    centerDoc(ram, 70);
    const int cap = addText(syn ? QStringLiteral("Синонимы") : QStringLiteral("Антонимы"), 200 * 100 / 70, 210 * 100 / 70, 20);
    centerDoc(cap, 70);
    const int w0 = addText(t[0], 270 * 100 / 70, 250 * 100 / 70, 30);
    const int tr = addText(QStringLiteral("-"), sprites[w0].x + sprites[w0].w, 357, 30, Qt::black, QStringLiteral("tr"));
    const int cr = addText(syn ? t[1] : t[2], sprites[tr].x + sprites[tr].w, 357, 30, QColor(0, 0, 255), QStringLiteral("correct"));
    sprites[cr].doctorOnly = true;
    doctorHint = syn ? t[1] : t[2];
    if (showHints) {
        // два варианта в фиксированном порядке: синоним, затем антоним
        const QStringList vars = {t[1], t[2]};
        int x = 270 * 100 / 70;
        for (const QString &v : vars) {
            const int i = addText(v, x, 330 * 100 / 70, 30, Qt::black, QStringLiteral("var"));
            x += sprites[i].w + 71;
        }
        addDoneButton(1290, 650);
    }
}

void MovewordsEngine::layout324() {
    // реплика расчёта позиций (слоты + слова подряд)
    const int hx = m_hostApplied ? m_hx : 0;
    const int hy = m_hostApplied ? m_hy : 0;
    int x = 210 * 100 / 80 + hx;
    const int y = 150 * 100 / 80 + hy;
    const int gap = 50 * 100 / 80;
    auto place = [&](int idx) {
        if (idx < 0) {
            return;
        }
        sprites[idx].x = x;
        sprites[idx].y = y;
        x += sprites[idx].w;
    };
    auto placeSlot = [&](int k) {
        const int slot = indexByName(QStringLiteral("p%1").arg(k));
        const int cor = indexByName(QStringLiteral("correct%1").arg(k));
        int width = qMax(slot >= 0 ? sprites[slot].w : 0, cor >= 0 ? sprites[cor].w : 0);
        const int letter = m_slotLetter[k - 1];
        if (letter >= 0 && letter < sprites.size() && sprites[letter].visible) {
            width = sprites[letter].w;
            sprites[letter].x = x;
            sprites[letter].y = y;
            if (slot >= 0) sprites[slot].visible = false;
            if (cor >= 0) sprites[cor].visible = false;
        } else {
            if (letter >= 0 && (letter >= sprites.size() || !sprites[letter].visible)) {
                m_slotLetter[k - 1] = -1;
            }
            if (slot >= 0) sprites[slot].visible = true;
            if (cor >= 0) sprites[cor].visible = true;
        }
        if (slot >= 0) { sprites[slot].x = x; sprites[slot].y = y; }
        if (cor >= 0) { sprites[cor].x = x; sprites[cor].y = y; }
        x += width;
    };
    placeSlot(1);
    place(indexByName(QStringLiteral("word1")));
    x += gap;
    place(indexByName(QStringLiteral("word2")));
    placeSlot(2);
    place(indexByName(QStringLiteral("word22")));
    x += gap;
    place(indexByName(QStringLiteral("word3")));
    placeSlot(3);
}

void MovewordsEngine::build324() {
    const QStringList list = wordList();
    if (list.isEmpty()) {
        return;
    }
    const QStringList t = list[(currentEx - 1) % list.size()].split(QLatin1Char(';'));
    if (t.size() < 4) {
        return;
    }
    const QStringList p0 = t[0].split(QLatin1Char('|'));
    const QStringList p1l = t[1].split(QLatin1Char('|'));
    const QStringList p2l = t[2].split(QLatin1Char('|'));
    if (p0.size() < 2 || p1l.size() < 2 || p2l.size() < 2) {
        return;
    }
    const QColor blue(0, 0, 255);
    auto correct = [&](const QString &name, const QString &letter) {
        const int i = addText(letter, 0, 0, 40, blue, name);
        sprites[i].doctorOnly = true;
    };
    auto slot = [&](const QString &name) {
        const int i = addText(QStringLiteral(".."), 0, 0, 40, Qt::black, name);
        sprites[i].patientOnly = true;
    };
    correct(QStringLiteral("correct1"), p0[1].left(1));
    slot(QStringLiteral("p1"));
    addText(p0[1].mid(1), 0, 0, 40, Qt::black, QStringLiteral("word1"));
    addText(p1l[0], 0, 0, 40, Qt::black, QStringLiteral("word2"));
    correct(QStringLiteral("correct2"), p1l[1].left(1));
    slot(QStringLiteral("p2"));
    addText(p1l[1].mid(1), 0, 0, 40, Qt::black, QStringLiteral("word22"));
    addText(p2l[0], 0, 0, 40, Qt::black, QStringLiteral("word3"));
    correct(QStringLiteral("correct3"), p2l[1].left(1));
    slot(QStringLiteral("p3"));
    if (showHints) {
        const QStringList letters = t[3].split(QLatin1Char(' '), Qt::SkipEmptyParts);
        int x = 375;
        int n = 1;
        for (const QString &l : letters) {
            const int i = addText(l, x, 312, 40, Qt::black, QStringLiteral("b%1").arg(n++), true);
            x += sprites[i].w + 125;
        }
        addDoneButton(1200, 550);
    }
    layout324();
    doctorHint = p0[1].left(1) + QLatin1Char(' ') + p1l[1].left(1) + QLatin1Char(' ') + p2l[1].left(1);
}

// data.txt: записи через ';', файл начинается с \r\n, поэтому вопросы — строки 1..3.
// rez = currentEx/22 выбирает вопрос; картинки всегда из трёх строк. Пациент: координаты врача *2, картинки 100%.
void MovewordsEngine::build515() {
    const QString text = ExAssets::readAll(dataPath(QStringLiteral("data.txt")));
    if (text.isEmpty() || currentEx < 1) {
        return;
    }
    const QStringList records = text.split(QLatin1Char(';'));
    const int n = records.size();
    if (n <= 0) {
        return;
    }
    const double rez = double(currentEx) / double(n);
    int realEx = 0;
    int qLine = 0;
    if (rez <= 1.0) {
        realEx = currentEx - 1;
        qLine = 1;
    } else if (rez <= 2.0) {
        realEx = currentEx - n - 1;
        qLine = 2;
    } else if (rez <= 3.0) {
        realEx = currentEx - n * 2 - 1;
        qLine = 3;
    } else {
        return;
    }
    if (realEx < 0 || realEx >= n) {
        return;
    }
    const QString nl = text.contains(QStringLiteral("\r\n")) ? QStringLiteral("\r\n") : QStringLiteral("\n");
    const QStringList lines = records[realEx].split(nl);
    auto splitQ = [](const QString &line) -> QStringList {
        const int q = line.indexOf(QLatin1Char('?'));
        if (q < 0) {
            return {line, QString()};
        }
        return {line.left(q) + QStringLiteral("?"), line.mid(q + 1)};
    };
    if (qLine < lines.size()) {
        const QStringList qa = splitQ(lines[qLine]);
        m_answer = qa.value(1);
        // Единая раскладка пациента (×2) — зеркало врача масштабирует ту же сцену пропорционально.
        const int quest = addText(qa.value(0), 0, 100 * 2, 28, Qt::black, QStringLiteral("quest"));
        sprites[quest].setCenterX(1920);
    }
    // Порядок картинок задаём один раз на currentEx — до и после «Начать» раскладка та же.
    if (m_515OrderEx != currentEx) {
        m_515Order[0] = 0;
        m_515Order[1] = 1;
        m_515Order[2] = 2;
        for (int i = 2; i > 0; --i) {
            const int j = int(QRandomGenerator::global()->bounded(i + 1));
            qSwap(m_515Order[i], m_515Order[j]);
        }
        m_515OrderEx = currentEx;
    }
    const int px[3] = {170, 490, 310};
    const int py[3] = {150, 150, 350};
    for (int k = 0; k < 3; ++k) {
        const int src = m_515Order[k] + 1; // строки картинок 1..3
        if (src >= lines.size()) {
            break;
        }
        const QStringList qa = splitQ(lines[src]);
        if (qa.value(1).isEmpty()) {
            continue;
        }
        const int i = addImage(dataPath(qa.value(1) + QStringLiteral(".png")), px[k] * 2, py[k] * 2, qa.value(1));
        if (qa.value(1).compare(m_answer, Qt::CaseInsensitive) == 0) {
            // Правильный ответ: зелёная пунктирная рамка только у специалиста; задание видно на обоих экранах.
            sprites[i].dborder = true;
            sprites[i].dborderColor = QColor(0, 180, 0);
        }
    }
    addDoneButton(1590, 750);
}

// data.txt: фраза;вар1, вар2, вар3;N. Врач smaller=60, пациент *100/60 и шрифт/картинка 100%.
void MovewordsEngine::build521() {
    const QStringList list = wordList();
    if (currentEx < 1 || currentEx > list.size()) {
        return;
    }
    const QStringList t = list[currentEx - 1].split(QLatin1Char(';'));
    if (t.size() < 3) {
        return;
    }
    const QStringList vars = t[1].split(QLatin1Char(','));
    if (vars.size() < 3) {
        return;
    }
    m_answer = t[2].trimmed();
    const int line = addImage(dataPath(QStringLiteral("line.png")), 0, 140 * 100 / 60, QStringLiteral("line"));
    centerDoc(line, 60, 900);
    addText(t[0].trimmed(), 290 * 100 / 60, 145 * 100 / 60, 30, Qt::black, QStringLiteral("quest"));
    int x = 280 * 100 / 60;
    const int y = 210 * 100 / 60;
    const int gap = 20 * 100 / 60;
    for (int k = 0; k < 3; ++k) {
        // Варианты перетаскиваются к фразе (как movable words в оригинале).
        const int i = addText(vars[k].trimmed(), x, y, 30, Qt::black, QStringLiteral("var%1").arg(k + 1), true);
        x += sprites[i].w + gap;
    }
    addImage(dataPath(QString::number(currentEx) + QStringLiteral(".png")), 280 * 100 / 60, 350 * 100 / 60);
    addDoneButton(1580, 750);
}

void MovewordsEngine::build522() {
    if (p1 == QLatin1String("2")) {
        const QStringList list = ExAssets::readLines(dataPath(QStringLiteral("data2.txt")));
        if (currentEx < 1 || currentEx > list.size()) {
            return;
        }
        const QStringList t = list[currentEx - 1].split(QLatin1Char(';'));
        if (t.size() < 2) {
            return;
        }
        // Врач smaller=50, пациент *2 и картинки 100% — слот сразу под картинкой.
        const int left = addImage(dataPath(t[0] + QStringLiteral(".png")), 50 * 2, 200 * 2, QStringLiteral("p") + t[0]);
        addImage(dataPath(QStringLiteral("void.png")), 50 * 2, sprites[left].y + sprites[left].h,
                 QStringLiteral("void") + t[0]);
        const int right = addImage(dataPath(t[1] + QStringLiteral(".png")), 550 * 2, 200 * 2, QStringLiteral("p") + t[1]);
        addImage(dataPath(QStringLiteral("void.png")), 550 * 2, sprites[right].y + sprites[right].h,
                 QStringLiteral("void") + t[1]);
        addText(t[0], 390 * 2, 250 * 2, 30, Qt::black, t[0], true);
        addText(t[1], 390 * 2, 350 * 2, 30, Qt::black, t[1], true);
        addDoneButton(1550, 850);
        return;
    }
    const QStringList list = wordList();
    if (currentEx < 1 || currentEx > list.size()) {
        return;
    }
    const QStringList t = list[currentEx - 1].split(QLatin1Char(';'));
    if (t.size() < 5) {
        return;
    }
    m_answer = t.value(4).trimmed();
    addImage(dataPath(QStringLiteral("line.png")), 150 * 100 / 60, 90 * 100 / 60, QStringLiteral("line1"));
    addImage(dataPath(QStringLiteral("line.png")), 150 * 100 / 60, 190 * 100 / 60, QStringLiteral("line2"));
    addText(t[0].trimmed(), 150 * 100 / 60, 130 * 100 / 60, 30, Qt::black, QStringLiteral("quest1"));
    addText(t[1].trimmed(), 150 * 100 / 60, 220 * 100 / 60, 30, Qt::black, QStringLiteral("quest2"));
    const int v1 = addText(t[2].trimmed(), 400 * 100 / 60, 300 * 100 / 60, 30, Qt::black, QStringLiteral("var1"), true);
    addText(t[3].trimmed(), sprites[v1].x + sprites[v1].w + 100 * 100 / 60, 300 * 100 / 60, 30, Qt::black,
            QStringLiteral("var2"), true);
    addDoneButton(1580, 650);
}

// 6.1.2: недорисованный предмет + полупрозрачная дорисовка + подпись.
// currentEx = 1,3,5,...,59; файлы в алфавитном порядке GetFiles (как в WinForms).
// До showAll пациент видит только основу; после Верно/Неверно — всё.
void MovewordsEngine::build612() {
    // carray / cr из _612.cs: ключ = currentEx+1 (смещение дорисовки и базовые x/y).
    static const QHash<int, QPoint> carray = {
        {2, {-216, 2}}, {4, {4, 157}}, {6, {28, -25}}, {8, {-72, 71}}, {10, {36, -17}},
        {12, {-236, -22}}, {14, {35, -56}}, {16, {-206, 5}}, {18, {25, 88}}, {20, {-76, 24}},
        {22, {0, 122}}, {24, {-88, 7}}, {26, {-164, 0}}, {28, {-11, -115}}, {30, {-142, -18}},
        {32, {-235, 15}}, {34, {-243, 0}}, {36, {-182, 0}}, {38, {-244, 0}}, {40, {-152, 6}},
        {42, {133, -193}}, {44, {-235, 8}}, {46, {-100, 29}}, {48, {-240, 0}}, {50, {173, 55}},
        {52, {-90, 0}}, {54, {-180, 8}}, {56, {-244, 120}}, {58, {205, -160}}, {60, {164, -87}}};
    static const QHash<int, QPoint> cr = {
        {2, {0, 50}}, {4, {0, 250}}, {6, {0, 100}}, {8, {0, 130}}, {10, {0, 100}},
        {12, {0, 90}}, {14, {50, 70}}, {16, {0, 50}}, {18, {50, 150}}, {20, {0, 100}},
        {22, {50, 140}}, {24, {0, 100}}, {26, {30, 70}}, {28, {0, 100}}, {30, {0, 100}},
        {32, {0, 70}}, {34, {0, 100}}, {36, {0, 70}}, {38, {0, 100}}, {40, {30, 100}},
        {42, {150, 30}}, {44, {50, 100}}, {46, {50, 100}}, {48, {0, 120}}, {50, {200, 100}},
        {52, {140, 70}}, {54, {80, 70}}, {56, {80, 130}}, {58, {160, 100}}, {60, {100, 0}}};

    QDir dir(ExAssets::exnPath(runtime));
    QStringList pngs = dir.entryList(QStringList() << QStringLiteral("*.png"), QDir::Files, QDir::Name);
    // Как Directory.GetFiles: алфавитный список пар «N. имя 1/2.png»; currentEx=1,3,5,…
    if (currentEx < 1 || currentEx > pngs.size()) {
        return;
    }
    const QString stem = QFileInfo(pngs[currentEx - 1]).completeBaseName();
    const QString path1 = dataPath(stem + QStringLiteral(".png"));
    // Парный «… 2.png» — без учёта регистра (Вилка/вилка)
    QString path2 = path1;
    if (path1.endsWith(QStringLiteral("1.png"), Qt::CaseInsensitive)) {
        const QString want = QFileInfo(path1).fileName();
        QString stem2 = want;
        stem2.chop(5);
        stem2 += QStringLiteral("2.png");
        path2.clear();
        for (const QString &f : pngs) {
            if (QString::compare(f, stem2, Qt::CaseInsensitive) == 0) {
                path2 = dataPath(f);
                break;
            }
        }
        if (path2.isEmpty()) {
            path2 = dataPath(stem2);
        }
    }
    const int key = currentEx + 1;
    const QPoint off = carray.value(key);
    const QPoint base = cr.value(key);
    // Врач: smaller=80, second = base − coords*80/100.
    // Пациент (showall): smaller=100, координаты *100/80 — части стыкуются без зазора.
    const int docX0 = 250 + base.x();
    const int docY0 = 35 + base.y();
    const int docX1 = docX0 - off.x() * 80 / 100;
    const int docY1 = docY0 - off.y() * 80 / 100;
    const auto toScene = [](int v) { return v * 100 / 80; };

    const int i0 = addImage(path1, toScene(docX0), toScene(docY0), QStringLiteral("base"), 100);
    const int i1 = addImage(path2, toScene(docX1), toScene(docY1), QStringLiteral("second"), 100);
    // До оценки — полупрозрачная дорисовка у врача; после showAll — непрозрачная на обоих экранах
    sprites[i1].opacity = showAll ? 1.0 : (100.0 / 255.0);
    if (!showAll) {
        sprites[i1].doctorOnly = true;
    }

    QString wrd = stem;
    wrd.remove(QLatin1Char(' '));
    wrd.remove(QLatin1Char('.'));
    for (QChar d : QStringLiteral("0123456789")) {
        wrd.remove(d);
    }
    const int iw = addText(wrd, 0, toScene(550), 30, Qt::black, QStringLiteral("word"), false, 100);
    sprites[iw].x = toScene((900 - sprites[iw].w) / 2);
    if (!showAll) {
        sprites[iw].doctorOnly = true;
    }
}

void MovewordsEngine::reveal612() {
    showAll = true;
    rebuild(false);
}

// 6.1.3: картинка + «Что это» / «Назначение»; при p1=="show" — варианты (1cword/1word, 2cword/2word).
void MovewordsEngine::build613() {
    const QStringList list = wordList();
    if (currentEx < 1 || currentEx > list.size()) {
        return;
    }
    const QStringList tmp = list[currentEx - 1].split(QLatin1Char(';'));
    if (tmp.size() < 5) {
        return;
    }
    const QStringList what = tmp[1].split(QLatin1Char(','));
    const QStringList fun = tmp[2].split(QLatin1Char(','));
    const QString ansWhat = tmp[3].trimmed();
    const QString ansFun = tmp[4].trimmed();

    constexpr int kFont = 34;
    constexpr int kGap = 28;   // зазор между вариантами
    constexpr int kLeft = 80;
    constexpr int kRowGap = 28; // зазор между строками «Что это» / «Назначение»

    // Картинка крупнее (100% вместо 80%), сверху по центру зоны задания.
    const int pic = addImage(dataPath(QStringLiteral("%1.png").arg(currentEx)), kLeft, 40, QStringLiteral("pic"), 100);
    sprites[pic].x = (1600 - sprites[pic].w) / 2;
    if (sprites[pic].x < kLeft) {
        sprites[pic].x = kLeft;
    }

    const bool show = (p1 == QLatin1String("show"));
    int y = sprites[pic].y + sprites[pic].h + 50;

    auto addOptionRow = [&](const QString &label, const QStringList &opts, const QString &ans,
                            QChar kind, int rowY) {
        const int qi = addText(label, kLeft, rowY, kFont, Qt::black, QStringLiteral("quest"), false, 100);
        int x = sprites[qi].x + sprites[qi].w + kGap;
        if (show && opts.size() >= 3) {
            for (int k = 0; k < 3; ++k) {
                const QString nm = (ans == QString::number(k + 1))
                                       ? (QString(kind) + QStringLiteral("cword"))
                                       : (QString(kind) + QStringLiteral("word"));
                const int i = addText(opts[k].trimmed(), x, rowY, kFont, Qt::black, nm, false, 100);
                x = sprites[i].x + sprites[i].w + kGap;
            }
        }
        return sprites[qi].h;
    };

    const int h1 = addOptionRow(QStringLiteral("Что это:"), what, ansWhat, QLatin1Char('1'), y);
    y += h1 + kRowGap;
    addOptionRow(QStringLiteral("Назначение:"), fun, ansFun, QLatin1Char('2'), y);

    if (show) {
        addDoneButton(1580, 820);
        sprites.last().patientOnly = true;
    }

    // Восстановить подсветку выбора после rebuild(false)
    auto restoreSel = [this](int idx) {
        if (idx >= 0 && idx < sprites.size()) {
            sprites[idx].tint = QColor(56, 117, 242, 150);
        }
    };
    restoreSel(memIndex1);
    restoreSel(memIndex2);
}

// 6.1.4: рисование по памяти — одна картинка; у пациента Visible = picVisible (showp Tag).
void MovewordsEngine::build614() {
    QDir dir(ExAssets::exnPath(runtime));
    QStringList pngs = dir.entryList(QStringList() << QStringLiteral("*.png"), QDir::Files, QDir::Name);
    pngs.erase(std::remove_if(pngs.begin(), pngs.end(),
                               [](const QString &n) {
                                   return n == QLatin1String("hidep.png") || n == QLatin1String("showp.png");
                               }),
               pngs.end());
    if (currentEx < 1 || currentEx > pngs.size()) {
        return;
    }
    const int id = addImage(dataPath(pngs[currentEx - 1]), 0, 150, QStringLiteral("pic"));
    if (!sprites[id].pix.isNull()) {
        sprites[id].w = sprites[id].pix.width();
        sprites[id].h = sprites[id].pix.height();
    }
    sprites[id].x = (1920 - sprites[id].w) / 2;
    // doctorOnly → скрыто у пациента; врач всегда видит.
    sprites[id].doctorOnly = !picVisible;
}

QString MovewordsEngine::strip711Label(QString s) {
    s = QFileInfo(s).completeBaseName();
    s.replace(QStringLiteral("контур"), QString());
    s.remove(QLatin1Char('.'));
    for (QChar d : QStringLiteral("0123456789")) {
        s.remove(d);
    }
    s.remove(QLatin1Char(' '));
    if (s == QLatin1String("божьякоровка")) {
        return QStringLiteral("божья коровка");
    }
    if (s == QLatin1String("воздушныйшар")) {
        return QStringLiteral("воздушный шар");
    }
    if (s == QLatin1String("морскойконек")) {
        return QStringLiteral("морской конек");
    }
    if (s == QLatin1String("подъемныйкран")) {
        return QStringLiteral("подъемный кран");
    }
    return s;
}

// 7.1.1: две контурные картинки; фаза 0=Покажите → «Начать заново» → фаза 1=Подпишите.
void MovewordsEngine::build711() {
    QDir dir(ExAssets::exnPath(runtime));
    QStringList pngs = dir.entryList(QStringList() << QStringLiteral("*.png"), QDir::Files, QDir::Name);
    const int cu = (qBound(1, currentEx, 20) - 1) * 4;
    if (cu + 3 >= pngs.size()) {
        return;
    }
    QStringList contours;
    for (int k = 0; k < 4; ++k) {
        if (pngs[cu + k].contains(QStringLiteral("контур"))) {
            contours.append(dir.absoluteFilePath(pngs[cu + k]));
        }
    }
    if (contours.size() < 2) {
        return;
    }
    {
        const QString base = QFileInfo(pngs[cu]).completeBaseName();
        order711 = base.section(QLatin1Char(' '), 0, 0);
        order711.remove(QLatin1Char('.'));
    }
    const QString label1 = strip711Label(contours[0]);
    const QString label2 = strip711Label(contours[1]);
    auto keyOf = [](QString s) {
        s.remove(QLatin1Char(' '));
        return s;
    };
    const QString k1 = keyOf(label1);
    const QString k2 = keyOf(label2);
    const bool signMode = (phase711 == 1);
    const int picScale = 90;

    auto imageFile = [&](const QString &contourPath, const QString &key) {
        if (!podShown) {
            return QFileInfo(contourPath).fileName();
        }
        return order711 + QStringLiteral(". ") + key + QStringLiteral(".png");
    };

    const int pA = addImage(dataPath(imageFile(contours[0], k1)), 0, 180, QStringLiteral("p") + k1, picScale);
    const int pB = addImage(dataPath(imageFile(contours[1], k2)), 0, 180, QStringLiteral("p") + k2, picScale);
    const int gap = 120;
    const int totalW = sprites[pA].w + sprites[pB].w + gap;
    const int left = qMax(40, (1920 - totalW) / 2);
    sprites[pA].x = left;
    sprites[pB].x = left + sprites[pA].w + gap;

    if (!signMode) {
        // Покажите: подписи у специалиста над картинками
        const int dt1 = addText(label1, 0, 0, 26, Qt::black, k1 + QStringLiteral("_doc"), false, 100);
        const int dt2 = addText(label2, 0, 0, 26, Qt::black, k2 + QStringLiteral("_doc"), false, 100);
        sprites[dt1].doctorOnly = true;
        sprites[dt2].doctorOnly = true;
        sprites[dt1].x = sprites[pA].x + (sprites[pA].w - sprites[dt1].w) / 2;
        sprites[dt2].x = sprites[pB].x + (sprites[pB].w - sprites[dt2].w) / 2;
        sprites[dt1].y = qMax(20, sprites[pA].y - sprites[dt1].h - 18);
        sprites[dt2].y = qMax(20, sprites[pB].y - sprites[dt2].h - 18);
    }

    // Подписи внизу — на обоих экранах; в Подпишите активны (клик), без перетаскивания
    const QColor labelColor = signMode ? QColor(Qt::black) : QColor(160, 160, 160);
    const int pt1 = addText(label1, 0, 720, 28, labelColor, k1, false, 100);
    const int pt2 = addText(label2, 0, 790, 28, labelColor, k2, false, 100);
    sprites[pt1].x = (1920 - sprites[pt1].w) / 2;
    sprites[pt2].x = (1920 - sprites[pt2].w) / 2;
    sprites[pt1].movable = false;
    sprites[pt2].movable = false;

    // Выделение: в Подпишите — синяя рамка на обоих экранах (answer711);
    // в Покажите — пунктир у врача + рамка выбора пациента
    if (signMode) {
        if (!answer711.isEmpty()) {
            for (int i : {pA, pB}) {
                if (sprites[i].name == answer711) {
                    sprites[i].border = true;
                }
            }
        }
    } else {
        if (!answer711.isEmpty()) {
            for (int i : {pA, pB}) {
                if (sprites[i].name == answer711) {
                    sprites[i].dborder = true;
                }
            }
        }
        if (memIndex1 == pA || memIndex1 == pB) {
            sprites[memIndex1].border = true;
        }
    }

    snapshotHome();

    addDoneButton(1550 + 35, 600 + 85 + 65);
    sprites.last().patientOnly = true;
}

void MovewordsEngine::setPod711(bool filled) {
    if (filled) {
        fillPods711();
        emit changed();
        return;
    }
    podShown = false;
    rebuild(false);
}

bool MovewordsEngine::progress711() const {
    if (touched711) {
        return true;
    }
    if (!answer711.isEmpty()) {
        return true;
    }
    for (const ExSprite &s : sprites) {
        if (s.border) {
            return true;
        }
    }
    if (phase711 == 1 && !m_home.isEmpty()) {
        for (int i = 0; i < sprites.size() && i < m_home.size(); ++i) {
            if (sprites[i].isText && !sprites[i].doctorOnly && !sprites[i].name.endsWith(QLatin1String("_doc"))
                && sprites[i].name != QLatin1String("done")
                && (sprites[i].x != m_home[i].x() || sprites[i].y != m_home[i].y())) {
                return true;
            }
        }
    }
    return false;
}

void MovewordsEngine::settle711() {
    if (runtime != QLatin1String("7.1.1") || block) {
        return;
    }
    if (!progress711()) {
        return;
    }
    emit resultRecorded(true);
    block = true;
}

void MovewordsEngine::again711() {
    if (phase711 == 0) {
        // Процедура: Покажите → «Начать заново» → Подпишите (не считать ошибкой).
        phase711 = 1;
    } else {
        // Повтор фазы Подпишите / выполненное задание заново.
        settle711();
    }
    podShown = false;
    answer711.clear();
    touched711 = false;
    block = false;
    memIndex1 = -1;
    memIndex2 = -1;
    rebuild(false);
}

void MovewordsEngine::fillPods711() {
    if (podShown) {
        return;
    }
    podShown = true;
    for (ExSprite &s : sprites) {
        if (!s.name.startsWith(QLatin1Char('p')) || s.isText) {
            continue;
        }
        const QString key = s.name.mid(1);
        const QString candidate = order711 + QStringLiteral(". ") + key + QStringLiteral(".png");
        const QString path = dataPath(candidate);
        if (QFileInfo::exists(path)) {
            const int ox = s.x;
            const int oy = s.y;
            const int ow = s.w;
            const int oh = s.h;
            s.setImage(path, 90);
            s.x = ox + (ow - s.w) / 2;
            s.y = oy + (oh - s.h) / 2;
        }
    }
}

int MovewordsEngine::selectedPic711() const {
    for (int i = 0; i < sprites.size(); ++i) {
        if (sprites[i].border && sprites[i].name.startsWith(QLatin1Char('p')) && !sprites[i].isText) {
            return i;
        }
    }
    return -1;
}

bool MovewordsEngine::labelUnderPic711(int labelIdx, int picIdx) const {
    if (labelIdx < 0 || picIdx < 0 || labelIdx >= sprites.size() || picIdx >= sprites.size()) {
        return false;
    }
    const ExSprite &lb = sprites[labelIdx];
    const ExSprite &pic = sprites[picIdx];
    const int cx = lb.x + lb.w / 2;
    return lb.y >= pic.y + pic.h - 8 && cx > pic.x && cx < pic.x + pic.w;
}

void MovewordsEngine::returnLabel711(int labelIdx) {
    if (labelIdx < 0 || labelIdx >= sprites.size() || labelIdx >= m_home.size()) {
        return;
    }
    sprites[labelIdx].x = m_home[labelIdx].x();
    sprites[labelIdx].y = m_home[labelIdx].y();
}

void MovewordsEngine::placeLabel711(int labelIdx) {
    if (labelIdx < 0 || labelIdx >= sprites.size()) {
        return;
    }
    const int pic = selectedPic711();
    if (pic < 0) {
        if (labelIdx < m_home.size()
            && (sprites[labelIdx].x != m_home[labelIdx].x() || sprites[labelIdx].y != m_home[labelIdx].y())) {
            returnLabel711(labelIdx);
            touched711 = true;
        }
        return;
    }
    if (labelUnderPic711(labelIdx, pic)) {
        returnLabel711(labelIdx);
        touched711 = true;
        return;
    }
    for (int i = 0; i < sprites.size(); ++i) {
        if (i == labelIdx || !sprites[i].isText || sprites[i].doctorOnly
            || sprites[i].name.endsWith(QLatin1String("_doc")) || sprites[i].name == QLatin1String("done")) {
            continue;
        }
        if (labelUnderPic711(i, pic)) {
            returnLabel711(i);
        }
    }
    sprites[labelIdx].x = sprites[pic].x + (sprites[pic].w - sprites[labelIdx].w) / 2;
    sprites[labelIdx].y = sprites[pic].y + sprites[pic].h + 14;
    touched711 = true;
}

// 7.1.2: одна стилизованная картинка (currentEx 1..30 → 1.png..30.png).
void MovewordsEngine::build712() {
    const int n = qBound(1, currentEx, 30);
    const int id = addImage(dataPath(QStringLiteral("%1.png").arg(n)), 0, 150, QStringLiteral("pic"));
    if (!sprites[id].pix.isNull()) {
        sprites[id].w = sprites[id].pix.width();
        sprites[id].h = sprites[id].pix.height();
    }
    sprites[id].x = (1920 - sprites[id].w) / 2;
}

// 7.2.1: две рамки + две фразы (self/other); пациент перетаскивает в рамки.
void MovewordsEngine::build721() {
    const QStringList list = wordList();
    if (currentEx < 1 || currentEx > list.size()) {
        return;
    }
    const QStringList tmp = list[currentEx - 1].split(QLatin1Char(';'));
    if (tmp.size() < 3) {
        return;
    }
    const int scale = 100;
    const int fontSz = 36;
    // Рамки шире и с большим зазором — длинные фразы («Натираю увлажняющим кремом») с запасом
    const int bw = 820;
    const int bh = 320;
    const int gap = 100;
    const int totalW = bw * 2 + gap;
    const int x0 = (1920 - totalW) / 2;
    const int y0 = 140;
    const int b1 = addImage(dataPath(QStringLiteral("1.png")), x0, y0, QStringLiteral("border1"), scale);
    sprites[b1].w = bw;
    sprites[b1].h = bh;
    if (!sprites[b1].pix.isNull()) {
        sprites[b1].pix = sprites[b1].pix.scaled(bw, bh, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    const int b2 = addImage(dataPath(QStringLiteral("2.png")), x0 + bw + gap, y0, QStringLiteral("border2"), scale);
    sprites[b2].w = bw;
    sprites[b2].h = bh;
    if (!sprites[b2].pix.isNull()) {
        sprites[b2].pix = sprites[b2].pix.scaled(bw, bh, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    const QString n0 = (tmp[2].trimmed() == QLatin1String("1")) ? QStringLiteral("self") : QStringLiteral("other");
    const QString n1 = (tmp[2].trimmed() == QLatin1String("2")) ? QStringLiteral("self") : QStringLiteral("other");
    const int phraseY1 = y0 + bh + 40;
    const int phraseY2 = phraseY1 + 80;
    const int w0 = addText(tmp[0].trimmed(), 0, phraseY1, fontSz, Qt::black, n0, true, scale);
    sprites[w0].setCenterX(1920);
    const int w1 = addText(tmp[1].trimmed(), 0, phraseY2, fontSz, Qt::black, n1, true, scale);
    sprites[w1].setCenterX(1920);
    snapshotHome();
    addDoneButton(1580, 800); // выше на ~100px, чтобы не выходила за низ
    sprites.last().patientOnly = true;
}

// ---------------- ввод пациента ----------------

void MovewordsEngine::toggleExclusive(int idx, const QStringList &names) {
    const bool was = sprites[idx].border;
    for (ExSprite &s : sprites) {
        if (names.contains(s.name) || s.name.isEmpty()) {
            s.border = false;
        }
    }
    sprites[idx].border = !was;
}

void MovewordsEngine::pressDone() {
    if (runtime == QLatin1String("2.2.3")) {
        const int ot = indexByName(QStringLiteral("ot"));
        const int not_ = indexByName(QStringLiteral("not"));
        if (ot >= 0 && sprites[ot].border) {
            sprites[ot].green = true;
            finishDone(false);
        } else if (not_ >= 0 && sprites[not_].border) {
            sprites[not_].red = true;
            finishDone(true);
        }
    } else if (runtime == QLatin1String("2.2.4")) {
        for (int i = 0; i < sprites.size(); ++i) {
            if (sprites[i].border && sprites[i].name == QLatin1String("not")) {
                sprites[i].red = true;
                finishDone(true);
                return;
            }
        }
        for (int i = 0; i < sprites.size(); ++i) {
            if (sprites[i].border && sprites[i].name == QLatin1String("ot")) {
                sprites[i].green = true;
                finishDone(false);
                return;
            }
        }
    } else if (runtime == QLatin1String("2.2.5")) {
        bool wrong = false;
        bool any = false;
        for (const ExSprite &s : sprites) {
            if (s.border) {
                any = true;
                if (s.name != QLatin1String("ot")) {
                    wrong = true;
                }
            }
        }
        if (!any) {
            return;
        }
        for (ExSprite &s : sprites) {
            if (s.border && s.name != QLatin1String("ot")) {
                s.red = true;
            }
        }
        if (!wrong) {
            const int ot = indexByName(QStringLiteral("ot"));
            if (ot >= 0) {
                sprites[ot].green = true;
            }
        }
        finishDone(wrong);
    } else if (runtime == QLatin1String("2.2.6")) {
        // порядок по Y
        QVector<int> idx;
        for (int i = 0; i < sprites.size(); ++i) {
            if (sprites[i].movable) {
                idx.append(i);
            }
        }
        std::sort(idx.begin(), idx.end(), [&](int a, int b) { return sprites[a].y < sprites[b].y; });
        const QStringList order = m_order.split(QLatin1Char(';'), Qt::SkipEmptyParts);
        bool ok = idx.size() == order.size();
        for (int k = 0; ok && k < idx.size(); ++k) {
            ok = sprites[idx[k]].name.toInt() == order[k].trimmed().toInt();
        }
        const int rm = indexByName(QStringLiteral("rm1"));
        if (rm >= 0) {
            (ok ? sprites[rm].green : sprites[rm].red) = true;
        }
        finishDone(!ok);
    } else if (runtime == QLatin1String("3.1.1")) {
        if (m_mem < 0) {
            return;
        }
        const bool ok = sprites[m_mem].name == QLatin1String("cot");
        (ok ? sprites[m_mem].green : sprites[m_mem].red) = true;
        finishDone(!ok);
    } else if (runtime == QLatin1String("3.1.2")) {
        QVector<int> idx;
        for (int i = 0; i < sprites.size(); ++i) {
            if (sprites[i].movable && sprites[i].y <= m_lineMax) {
                idx.append(i);
            }
        }
        std::sort(idx.begin(), idx.end(), [&](int a, int b) { return sprites[a].x < sprites[b].x; });
        QString word;
        for (int i : idx) {
            word += sprites[i].word;
        }
        const int first = indexByName(QStringLiteral("first"));
        const int skip = first >= 0 ? sprites[first].word.size() : 2;
        const bool ok = word == m_order || (m_order.size() >= skip && word == m_order.mid(skip));
        const int ram = indexByName(QStringLiteral("ram"));
        if (ram >= 0) {
            (ok ? sprites[ram].green : sprites[ram].red) = true;
        }
        finishDone(!ok);
    } else if (runtime == QLatin1String("3.2.3")) {
        if (m_mem < 0) {
            return;
        }
        const int cor = indexByName(QStringLiteral("correct"));
        const bool ok = cor >= 0 && sprites[m_mem].word == sprites[cor].word;
        (ok ? sprites[m_mem].green : sprites[m_mem].red) = true;
        finishDone(!ok);
    } else if (runtime == QLatin1String("3.2.4")) {
        if (m_slotLetter[0] < 0 || m_slotLetter[1] < 0 || m_slotLetter[2] < 0) {
            return;
        }
        bool wrong = false;
        for (int k = 1; k <= 3; ++k) {
            const int cor = indexByName(QStringLiteral("correct%1").arg(k));
            const int let = m_slotLetter[k - 1];
            const bool ok = cor >= 0 && sprites[let].word == sprites[cor].word;
            (ok ? sprites[let].green : sprites[let].red) = true;
            if (!ok) {
                wrong = true;
            }
        }
        finishDone(wrong);
    } else if (runtime == QLatin1String("5.1.5")) {
        if (m_mem < 0 || m_mem >= sprites.size()) {
            return;
        }
        sprites[m_mem].border = false;
        const bool ok = sprites[m_mem].name.compare(m_answer, Qt::CaseInsensitive) == 0;
        (ok ? sprites[m_mem].green : sprites[m_mem].red) = true;
        finishDone(!ok);
    } else if (runtime == QLatin1String("5.2.1")) {
        if (m_mem < 0 || m_mem >= sprites.size() || sprites[m_mem].name.size() < 4) {
            return;
        }
        const bool ok = sprites[m_mem].name.mid(3, 1) == m_answer;
        const int line = indexByName(QStringLiteral("line"));
        if (line >= 0) {
            (ok ? sprites[line].green : sprites[line].red) = true;
        }
        if (!ok) {
            const int cor = indexByName(QStringLiteral("var") + m_answer);
            if (cor >= 0) {
                sprites[cor].green = true;
            }
        }
        finishDone(!ok);
    } else if (runtime == QLatin1String("5.2.2") && p1 == QLatin1String("2")) {
        if (m_mem < 0 || m_mem2 < 0 || m_mem >= sprites.size() || m_mem2 >= sprites.size()) {
            return;
        }
        int index1 = -1;
        int index2 = -1;
        for (int i = 0; i < sprites.size(); ++i) {
            if (sprites[i].name.isEmpty() || sprites[i].name[0] != QLatin1Char('v')) {
                continue;
            }
            if (index1 < 0) {
                index1 = i;
            } else if (index2 < 0) {
                index2 = i;
            }
        }
        if (index1 < 0 || index2 < 0) {
            return;
        }
        auto tail = [](const QString &name) { return name.mid(4); };
        bool wrong = false;
        auto paint = [&](bool ok) {
            sprites[m_mem].green = sprites[m_mem2].green = ok;
            sprites[m_mem].red = sprites[m_mem2].red = !ok;
            wrong = !ok;
        };
        if (sprites[index1].x == sprites[m_mem].x) {
            paint(tail(sprites[index1].name) == sprites[m_mem].name && tail(sprites[index2].name) == sprites[m_mem2].name);
        }
        if (sprites[index1].x == sprites[m_mem2].x) {
            paint(tail(sprites[index1].name) == sprites[m_mem2].name && tail(sprites[index2].name) == sprites[m_mem].name);
        }
        finishDone(wrong);
    } else if (runtime == QLatin1String("5.2.2")) {
        if (m_mem < 0 || m_mem2 < 0 || m_mem >= sprites.size() || m_mem2 >= sprites.size()) {
            QMessageBox::information(nullptr, QString(), QStringLiteral("Разместите все слова на места"));
            return;
        }
        bool wrong = true;
        const QString n1 = sprites[m_mem].name;
        const QString n2 = sprites[m_mem2].name;
        if (n1 == QLatin1String("var1") && m_answer != QLatin1String("r") && n2 == QLatin1String("var2")) {
            wrong = false;
        }
        if (n1 == QLatin1String("var2") && m_answer == QLatin1String("r") && n2 == QLatin1String("var1")) {
            wrong = false;
        }
        sprites[m_mem].green = sprites[m_mem2].green = !wrong;
        sprites[m_mem].red = sprites[m_mem2].red = wrong;
        finishDone(wrong);
    } else if (runtime == QLatin1String("6.1.3")) {
        if (memIndex1 < 0 || memIndex2 < 0 || memIndex1 >= sprites.size() || memIndex2 >= sprites.size()) {
            return;
        }
        bool wrong = false;
        auto mark = [this](int idx) {
            const QString &nm = sprites[idx].name;
            const bool ok = nm.size() >= 2 && nm.at(1) == QLatin1Char('c');
            sprites[idx].tint = QColor(0, 0, 0, 0);
            sprites[idx].green = ok;
            sprites[idx].red = !ok;
            return !ok;
        };
        // Оба ряда красим всегда (не short-circuit ||)
        const bool w1 = mark(memIndex1);
        const bool w2 = mark(memIndex2);
        wrong = w1 || w2;
        finishDone(wrong);
    } else if (runtime == QLatin1String("7.1.1")) {
        if (phase711 == 0) {
            // Покажите: пациент выбирает ту же картинку, что отметил врач
            if (answer711.isEmpty() || memIndex1 < 0 || memIndex1 >= sprites.size()) {
                return;
            }
            const bool ok = sprites[memIndex1].name == answer711;
            sprites[memIndex1].border = false;
            sprites[memIndex1].dborder = false;
            sprites[memIndex1].green = ok;
            sprites[memIndex1].red = !ok;
            finishDone(!ok);
            return;
        }
        // Подпишите: обе подписи под своими картинками → контуры становятся предметными
        QVector<int> pics;
        QVector<int> labels;
        for (int i = 0; i < sprites.size(); ++i) {
            if (sprites[i].name.startsWith(QLatin1Char('p')) && !sprites[i].isText) {
                pics.append(i);
            } else if (sprites[i].isText && !sprites[i].doctorOnly && !sprites[i].name.endsWith(QLatin1String("_doc"))
                       && sprites[i].name != QLatin1String("done")) {
                labels.append(i);
            }
        }
        if (pics.size() < 2 || labels.size() < 2) {
            return;
        }
        // Обе картинки должны быть подписаны (подпись под каждой)
        bool bothPlaced = true;
        for (int pic : pics) {
            bool has = false;
            for (int lb : labels) {
                if (labelUnderPic711(lb, pic)) {
                    has = true;
                    break;
                }
            }
            if (!has) {
                bothPlaced = false;
                break;
            }
        }
        if (!bothPlaced) {
            return;
        }
        bool ok = true;
        for (int pic : pics) {
            const QString key = sprites[pic].name.mid(1);
            int matchLabel = -1;
            for (int lb : labels) {
                if (sprites[lb].name == key) {
                    matchLabel = lb;
                    break;
                }
            }
            if (matchLabel < 0 || !labelUnderPic711(matchLabel, pic)) {
                ok = false;
            }
        }
        fillPods711();
        for (int pic : pics) {
            sprites[pic].border = true; // рамки остаются и красятся
            sprites[pic].dborder = false;
            sprites[pic].green = ok;
            sprites[pic].red = !ok;
        }
        for (int lb : labels) {
            sprites[lb].green = ok;
            sprites[lb].red = !ok;
        }
        finishDone(!ok);
    } else if (runtime == QLatin1String("7.2.1")) {
        if (memIndex1 < 0 || memIndex2 < 0 || memIndex1 >= sprites.size() || memIndex2 >= sprites.size()) {
            return;
        }
        const bool ok = sprites[memIndex1].name == QLatin1String("self");
        sprites[memIndex1].green = sprites[memIndex2].green = ok;
        sprites[memIndex1].red = sprites[memIndex2].red = !ok;
        finishDone(!ok);
    }
}

void MovewordsEngine::patientPress(const QPoint &p) {
    ExEngine::patientPress(p);
    // 3.2.4 письменно: когда все три пропуска заполнены, буквы больше не двигаются.
    // 26.2 устно+подсказка: банк копируется — буквы банка можно брать всегда.
    const bool copyLetters = runtime == QLatin1String("3.2.4") && showHints && p1 == QStringLiteral("Устно");
    if (!copyLetters && runtime == QLatin1String("3.2.4") && m_moving >= 0
        && sprites[m_moving].name.startsWith(QLatin1Char('b')) && m_slotLetter[0] >= 0 && m_slotLetter[1] >= 0
        && m_slotLetter[2] >= 0) {
        m_dragging = false;
    }
}

void MovewordsEngine::patientMove(const QPoint &p) {
    // 21.5 / 21.1: только вертикаль, X остаётся по левому краю (m_start / home).
    if (runtime == QLatin1String("2.2.6") && (p1 == QLatin1String("2")) && m_moving >= 0 && m_dragging
        && m_moving < sprites.size() && sprites[m_moving].movable) {
        ExSprite &s = sprites[m_moving];
        s.x = m_start.x();
        const int ny = p.y() - m_off.y();
        if (s.patientY >= 0) {
            const int dy = s.patientY - s.y;
            s.patientY = ny;
            s.y = ny - dy;
        } else {
            s.y = ny;
        }
        emit changed();
        return;
    }
    ExEngine::patientMove(p);
}

// MouseUp: pressDone и выбор варианта срабатывают по спрайту, на котором нажали (точка отпускания не проверяется)
bool MovewordsEngine::releaseClick(int mv) {
    ExSprite &s = sprites[mv];
    if (s.name == QLatin1String("done")) {
        pressDone();
        emit changed();
        return true;
    }
    if ((runtime == QLatin1String("2.2.3") || runtime == QLatin1String("2.2.4")) &&
        (s.name == QLatin1String("ot") || s.name == QLatin1String("not"))) {
        toggleExclusive(mv, {QStringLiteral("ot"), QStringLiteral("not")});
        emit changed();
        return true;
    }
    if (runtime == QLatin1String("2.2.5") && (s.name.isEmpty() || s.name == QLatin1String("ot"))) {
        toggleExclusive(mv, {QStringLiteral("ot")});
        emit changed();
        return true;
    }
    // 6.1.3: клик по варианту «Что это» (1*) / «Назначение» (2*) — синяя подсветка.
    if (runtime == QLatin1String("6.1.3") && !s.name.isEmpty() && s.name != QLatin1String("done")
        && s.name != QLatin1String("pic") && s.name != QLatin1String("quest")) {
        const QChar kind = s.name.at(0);
        if (kind == QLatin1Char('1') || kind == QLatin1Char('2')) {
            for (ExSprite &o : sprites) {
                if (!o.name.isEmpty() && o.name.at(0) == kind) {
                    o.tint = QColor(0, 0, 0, 0);
                }
            }
            s.tint = QColor(56, 117, 242, 150);
            if (kind == QLatin1Char('1')) {
                memIndex1 = mv;
            } else {
                memIndex2 = mv;
            }
            emit changed();
            return true;
        }
    }
    // 7.1.1 Покажите: клик пациента по картинке — свой выбор (синяя рамка)
    if (runtime == QLatin1String("7.1.1") && phase711 == 0 && s.name.startsWith(QLatin1Char('p')) && !s.isText) {
        const bool was = s.border;
        for (ExSprite &o : sprites) {
            if (o.name.startsWith(QLatin1Char('p')) && !o.isText) {
                o.border = false;
            }
        }
        if (!was) {
            s.border = true;
            memIndex1 = mv;
        } else {
            memIndex1 = -1;
        }
        touched711 = true;
        emit changed();
        return true;
    }
    // 7.1.1 Подпишите: прикосновение к подписи — под выделенную картинку / назад (без перетаскивания)
    if (runtime == QLatin1String("7.1.1") && phase711 == 1 && s.name != QLatin1String("done") && s.isText
        && !s.doctorOnly && !s.name.endsWith(QLatin1String("_doc"))) {
        placeLabel711(mv);
        emit changed();
        return true;
    }
    return false;
}

void MovewordsEngine::sortWordsInLine(int lineMax, int left, int y, int gap) {
    QVector<int> idx;
    for (int i = 0; i < sprites.size(); ++i) {
        if (sprites[i].movable && sprites[i].y <= lineMax) {
            idx.append(i);
        }
    }
    std::sort(idx.begin(), idx.end(), [&](int a, int b) { return sprites[a].x < sprites[b].x; });
    int x = left;
    for (int i : idx) {
        sprites[i].x = x;
        sprites[i].y = y;
        x += sprites[i].w + gap;
    }
}

void MovewordsEngine::patientRelease(const QPoint &p) {
    const int mv = m_moving;
    const bool wasDragging = m_dragging;
    ExEngine::patientRelease(p);
    if (mv < 0 || mv >= sprites.size() || block || !wasDragging) {
        return;
    }
    if (releaseClick(mv)) {
        return;
    }
    ExSprite &s = sprites[mv];
    const QPoint start = m_start;

    if (runtime == QLatin1String("1.2.2") && s.name == QLatin1String("otg")) {
        const int phrase = 0;
        if (m_mem >= 0 && m_mem != mv) {
            sprites[m_mem].x = m_home[m_mem].x();
            sprites[m_mem].y = m_home[m_mem].y();
        }
        m_mem = mv;
        s.x = sprites[phrase].x + sprites[phrase].w;
        s.y = sprites[phrase].y;
        const int otv = indexByName(QStringLiteral("otv"));
        if (otv >= 0) {
            sprites[otv].visible = false;
        }
    } else if (runtime == QLatin1String("2.1.1") && s.movable) {
        s.border = false;
        sortWordsInLine(m_lineMax, m_sortLeft, m_sortY, m_sortGap);
    } else if (runtime == QLatin1String("3.1.2") && s.movable) {
        sortWordsInLine(m_lineMax, m_sortLeft, m_sortY + (m_sortAlt ? 0 : 0), m_sortGap);
    } else if (runtime == QLatin1String("3.1.1") && (s.name == QLatin1String("ot") || s.name == QLatin1String("cot"))) {
        const int pts = indexByName(QStringLiteral("points"));
        if (m_mem >= 0 && m_mem != mv) {
            const QPoint blank(sprites[m_mem].x, sprites[m_mem].y);
            const QPoint buf = m_memPos;
            m_memPos = start;
            s.x = blank.x();
            s.y = blank.y();
            sprites[m_mem].x = buf.x();
            sprites[m_mem].y = buf.y();
            m_mem = mv;
        } else if (m_mem < 0 && pts >= 0) {
            m_memPos = start;
            m_mem = mv;
            s.x = sprites[pts].x;
            s.y = sprites[pts].y;
            sprites[pts].visible = false;
        } else if (m_mem == mv && pts >= 0) {
            s.x = sprites[pts].x;
            s.y = sprites[pts].y;
        }
    } else if (runtime == QLatin1String("3.2.3") && s.name == QLatin1String("var")) {
        const int tr = indexByName(QStringLiteral("tr"));
        if (tr < 0) {
            return;
        }
        const QPoint slot(sprites[tr].x + sprites[tr].w, sprites[tr].y);
        if (m_mem >= 0 && m_mem != mv) {
            const QPoint buf = m_memPos;
            m_memPos = start;
            s.x = slot.x();
            s.y = slot.y();
            sprites[m_mem].x = buf.x();
            sprites[m_mem].y = buf.y();
            m_mem = mv;
        } else if (m_mem < 0) {
            m_memPos = start;
            m_mem = mv;
            s.x = slot.x();
            s.y = slot.y();
            const int cor = indexByName(QStringLiteral("correct"));
            if (cor >= 0) {
                sprites[cor].visible = false;
            }
        } else {
            s.x = slot.x();
            s.y = slot.y();
        }
    } else if (runtime == QLatin1String("2.2.6") && s.movable) {
        QVector<int> idx;
        for (int i = 0; i < sprites.size(); ++i) {
            if (sprites[i].movable) {
                idx.append(i);
            }
        }
        std::sort(idx.begin(), idx.end(), [&](int a, int b) { return sprites[a].y < sprites[b].y; });
        // 21.1/21.5: только вертикальная перестановка; X — левый край (home).
        const int rm = indexByName(QStringLiteral("rm1"));
        const int patDy = (rm >= 0 && sprites[rm].patientY >= 0) ? (sprites[rm].patientY - sprites[rm].y) : 0;
        for (int k = 0; k < idx.size() && k < m_slotsY.size(); ++k) {
            ExSprite &w = sprites[idx[k]];
            w.y = int(m_slotsY[k]);
            if (idx[k] < m_home.size()) {
                w.x = m_home[idx[k]].x();
            }
            if (w.patientY >= 0) {
                w.patientY = w.y + patDy;
            }
        }
    } else if (runtime == QLatin1String("3.2.4")
               && (s.name.startsWith(QLatin1Char('b')) || s.name.startsWith(QLatin1String("bc")))) {
        // Не держим ссылку на sprites[mv]: addText может переаллоцировать вектор.
        const QString letterWord = s.word;
        const QString letterName = s.name;
        int from = -1;
        for (int k = 0; k < 3; ++k) {
            if (m_slotLetter[k] == mv) {
                from = k;
            }
        }
        auto hit = [&](const QString &name) {
            const int i = indexByName(name);
            return i >= 0 && sprites[i].rect().contains(p);
        };
        int target = -1;
        for (int k = 1; k <= 3; ++k) {
            const int slot = indexByName(QStringLiteral("p%1").arg(k));
            bool on = slot >= 0 && sprites[slot].rect().adjusted(-40, -30, 40, 30).contains(p);
            const int letter = m_slotLetter[k - 1];
            if (letter >= 0 && letter < sprites.size() && letter != mv && sprites[letter].rect().contains(p)) {
                on = true;
            }
            if (k == 1) {
                on = on || hit(QStringLiteral("word1"));
            } else if (k == 2) {
                const int w2 = indexByName(QStringLiteral("word2"));
                const int w22 = indexByName(QStringLiteral("word22"));
                if (w2 >= 0 && w22 >= 0) {
                    const QRect span(QPoint(sprites[w2].x, sprites[w2].y),
                                     QPoint(sprites[w22].x + sprites[w22].w, sprites[w2].y + sprites[w2].h));
                    on = on || span.contains(p);
                }
            } else {
                on = on || hit(QStringLiteral("word3"));
            }
            if (on) {
                target = k;
            }
        }
        // 26.1: устно + подсказка — копия из банка; мимо слова — удаление копии; замена удаляет старую.
        const bool copyMode = showHints && p1 == QStringLiteral("Устно");
        auto retire = [&](int idx) {
            if (idx < 0 || idx >= sprites.size()) {
                return;
            }
            sprites[idx].visible = false;
            sprites[idx].movable = false;
            sprites[idx].name = QStringLiteral("_dead");
        };
        auto restoreHome = [&](int idx) {
            if (idx >= 0 && idx < sprites.size() && idx < m_home.size()) {
                sprites[idx].x = m_home[idx].x();
                sprites[idx].y = m_home[idx].y();
            }
        };
        if (copyMode) {
            const bool fromBank = from < 0 && letterName.startsWith(QLatin1Char('b'))
                && !letterName.startsWith(QLatin1String("bc"));
            if (target > 0) {
                const int prev = m_slotLetter[target - 1];
                if (from >= 0) {
                    m_slotLetter[from] = -1;
                }
                if (prev >= 0 && prev != mv) {
                    retire(prev);
                }
                if (fromBank) {
                    restoreHome(mv);
                    const int copy = addText(letterWord, 0, 0, 40, Qt::black,
                                             QStringLiteral("bc%1").arg(sprites.size()), true);
                    while (m_home.size() < sprites.size()) {
                        m_home.append(QPoint(0, 0));
                    }
                    m_home[copy] = QPoint(sprites[copy].x, sprites[copy].y);
                    m_slotLetter[target - 1] = copy;
                } else if (mv >= 0 && mv < sprites.size()) {
                    m_slotLetter[target - 1] = mv;
                }
            } else if (from >= 0) {
                retire(mv);
                m_slotLetter[from] = -1;
            } else if (fromBank) {
                restoreHome(mv);
            }
        } else if (target > 0) {
            const int prev = m_slotLetter[target - 1];
            if (from >= 0) {
                m_slotLetter[from] = -1;
            }
            if (prev >= 0 && prev != mv && prev < sprites.size()) {
                if (from >= 0) {
                    m_slotLetter[from] = prev;
                } else {
                    sprites[prev].x = start.x();
                    sprites[prev].y = start.y();
                }
            }
            m_slotLetter[target - 1] = mv;
        } else if (from >= 0) {
            m_slotLetter[from] = -1;
            restoreHome(mv);
        }
        layout324();
    } else if (runtime == QLatin1String("5.1.5")) {
        for (ExSprite &sp : sprites) {
            sp.border = false;
        }
        sprites[mv].border = true;
        m_mem = mv;
    } else if (runtime == QLatin1String("5.2.1")
               && (s.name == QLatin1String("var1") || s.name == QLatin1String("var2") || s.name == QLatin1String("var3"))) {
        const int quest = indexByName(QStringLiteral("quest"));
        if (quest >= 0) {
            if (m_mem >= 0 && m_mem != mv && m_mem < sprites.size()) {
                sprites[m_mem].x = start.x();
                sprites[m_mem].y = start.y();
            }
            s.x = sprites[quest].x + sprites[quest].w;
            s.y = sprites[quest].y;
            m_mem = mv;
        }
    } else if (runtime == QLatin1String("5.2.2") && p1 == QLatin1String("2")) {
        const bool slotLike = !s.name.isEmpty() && (s.name[0] == QLatin1Char('v') || s.name[0] == QLatin1Char('p'));
        if (!slotLike) {
            int ind = -1;
            for (int i = 0; i < sprites.size(); ++i) {
                if (sprites[i].hit(p.x(), p.y(), true)) {
                    ind = i;
                    break;
                }
            }
            const bool hitSlot = ind >= 0 && !sprites[ind].name.isEmpty()
                && (sprites[ind].name[0] == QLatin1Char('v') || sprites[ind].name[0] == QLatin1Char('p'));
            int target = ind;
            if (hitSlot && sprites[ind].name[0] == QLatin1Char('p')) {
                target = indexByName(QStringLiteral("void") + sprites[ind].name.mid(1));
            }
            if (hitSlot && target >= 0) {
                auto placeOn = [&](int word) {
                    sprites[word].x = sprites[target].x;
                    sprites[word].y = sprites[target].y + 7;
                };
                if (m_mem < 0 && m_mem2 < 0) {
                    m_mem = mv;
                    placeOn(mv);
                    m_anchor1 = QPoint(sprites[mv].x, sprites[mv].y);
                } else if (m_mem >= 0 && m_mem2 < 0 && m_mem < sprites.size()) {
                    if (qAbs(m_anchor1.x() - sprites[target].x) < 10) {
                        sprites[m_mem].x = start.x();
                        sprites[m_mem].y = start.y();
                        m_mem = mv;
                        placeOn(mv);
                        m_anchor1 = QPoint(sprites[mv].x, sprites[mv].y);
                    } else {
                        m_mem2 = mv;
                        placeOn(mv);
                        m_anchor2 = QPoint(sprites[mv].x, sprites[mv].y);
                    }
                } else if (m_mem >= 0 && m_mem2 >= 0 && m_mem < sprites.size() && m_mem2 < sprites.size()) {
                    qSwap(m_anchor1, m_anchor2);
                    sprites[m_mem].x = m_anchor1.x();
                    sprites[m_mem].y = m_anchor1.y();
                    sprites[m_mem2].x = m_anchor2.x();
                    sprites[m_mem2].y = m_anchor2.y();
                }
            }
        }
    } else if (runtime == QLatin1String("5.2.2")) {
        const int line1 = indexByName(QStringLiteral("line1"));
        const int line2 = indexByName(QStringLiteral("line2"));
        const int q1 = indexByName(QStringLiteral("quest1"));
        const int q2 = indexByName(QStringLiteral("quest2"));
        if (line1 >= 0 && line2 >= 0 && q1 >= 0 && q2 >= 0) {
            auto over = [&](int line) {
                const ExSprite &ln = sprites[line];
                return sprites[mv].x > ln.x && sprites[mv].x < ln.x + ln.w && sprites[mv].y > ln.y && sprites[mv].y < ln.y + ln.h;
            };
            auto park = [&](int word, int quest) {
                if (word >= 0 && word < sprites.size()) {
                    sprites[word].x = sprites[quest].x + sprites[quest].w;
                    sprites[word].y = sprites[quest].y;
                }
            };
            if (over(line1) && m_mem >= 0) {
                park(m_mem, q2);
                m_mem2 = m_mem;
                m_mem = mv;
                park(mv, q1);
            }
            if (over(line1) && m_mem < 0) {
                m_mem = mv;
                park(mv, q1);
            }
            if (over(line2) && m_mem2 >= 0) {
                park(m_mem2, q1);
                m_mem = m_mem2;
                m_mem2 = mv;
                park(mv, q2);
            }
            if (over(line2) && m_mem2 < 0) {
                m_mem2 = mv;
                park(mv, q2);
            }
        }
    } else if (runtime == QLatin1String("7.2.1") && s.movable) {
        auto hitBorder = [&](const QString &name) {
            const int bi = indexByName(name);
            return bi >= 0 && sprites[bi].hit(p.x(), p.y(), true);
        };
        auto snap = [&](int word, const QString &border) {
            const int bi = indexByName(border);
            if (bi < 0 || word < 0) {
                return;
            }
            // По горизонтали с небольшим отступом, по вертикали — середина блока
            sprites[word].x = sprites[bi].x + (sprites[bi].w - sprites[word].w) / 2;
            sprites[word].y = sprites[bi].y + (sprites[bi].h - sprites[word].h) / 2;
        };
        if (hitBorder(QStringLiteral("border1"))) {
            if (memIndex1 >= 0 && memIndex1 != mv) {
                snap(memIndex1, QStringLiteral("border2"));
                memIndex2 = memIndex1;
            }
            memIndex1 = mv;
            snap(mv, QStringLiteral("border1"));
        } else if (hitBorder(QStringLiteral("border2"))) {
            if (memIndex2 >= 0 && memIndex2 != mv) {
                snap(memIndex2, QStringLiteral("border1"));
                memIndex1 = memIndex2;
            }
            memIndex2 = mv;
            snap(mv, QStringLiteral("border2"));
        } else if (mv < m_home.size()) {
            s.x = m_home[mv].x();
            s.y = m_home[mv].y();
            if (memIndex1 == mv) {
                memIndex1 = -1;
            }
            if (memIndex2 == mv) {
                memIndex2 = -1;
            }
        }
    }
    emit changed();
}

// ---------------- действия врача ----------------

void MovewordsEngine::doctorClick(const QPoint &p, Qt::MouseButton button) {
    if (runtime == QLatin1String("7.1.1")) {
        if (block) {
            return;
        }
        // Подпишите — только ПКМ, рамка на обоих экранах; Покажите — ЛКМ/ПКМ, пунктир у врача
        if (phase711 == 1) {
            if (button != Qt::RightButton) {
                return;
            }
        } else if (button != Qt::LeftButton && button != Qt::RightButton) {
            return;
        }
        const int i = topAt(p, false);
        if (i < 0 || !sprites[i].name.startsWith(QLatin1Char('p')) || sprites[i].isText) {
            return;
        }
        if (phase711 == 1) {
            const bool was = sprites[i].border;
            for (ExSprite &o : sprites) {
                if (o.name.startsWith(QLatin1Char('p')) && !o.isText) {
                    o.border = false;
                }
            }
            if (!was) {
                sprites[i].border = true;
                answer711 = sprites[i].name;
            } else {
                answer711.clear();
            }
        } else {
            const bool was = sprites[i].dborder;
            for (ExSprite &o : sprites) {
                o.dborder = false;
            }
            if (!was) {
                sprites[i].dborder = true;
                answer711 = sprites[i].name;
            } else {
                answer711.clear();
            }
        }
        touched711 = true;
        emit changed();
        return;
    }
    if (button == Qt::LeftButton) {
        doctorClick(p);
    }
}

void MovewordsEngine::doctorClick(const QPoint &p) {
    const int i = topAt(p, false);
    if (i < 0) {
        return;
    }
    if (runtime == QLatin1String("2.1.1") && sprites[i].movable && sprites[i].word.size() > 2) {
        sprites[i].border = !sprites[i].border; // подсказка пациенту: рамка на слове
    } else if (runtime == QLatin1String("2.1.2") && sprites[i].name == QLatin1String("otv")) {
        sprites[i].name = QStringLiteral("showotv");
        sprites[i].doctorOnly = false;
    } else if (runtime == QLatin1String("2.1.3") && sprites[i].name.startsWith(QLatin1String("repl"))) {
        const int n = sprites[i].name.mid(4).toInt();
        const QString word = sprites[i].word;
        if (n >= 1 && n <= m_sentence.size()) {
            m_sentence[n - 1] = word;
        }
        for (int k = 0; k < m_replacements.size(); ++k) {
            int digits = 0;
            if (leadingNumber(m_replacements[k], &digits) == n && m_replacements[k].mid(digits) == word) {
                m_replacements.removeAt(k);
                break;
            }
        }
        layout213();
        return;
    }
    emit changed();
}
