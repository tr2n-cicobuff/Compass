// Sidebar.cpp

#include "Sidebar.h"

#include "Theme.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>

namespace compass {

namespace {

// Sizes from the HTML version (in pixels).
constexpr int kMargin = 4;          // space around the frame for corners and shadow
constexpr int kBorder = 3;          // frame thickness
constexpr int kRadius = 10;
constexpr int kVerticalWidth = 128; // frame width in the wide window
constexpr int kGap = 6;             // gap between buttons
constexpr int kIconPx = 20;

// Vine along the menu edge: a 7×14 tile of 2 px cells, repeated top to bottom.
// g — stem (accent colour), p — flower, l — light flower centre, '.' — empty.
constexpr const char *kVine[14] = {
    "...g...", "...g...", "..gg...", ".plg...", ".p.g...", "...g...", "...gg..",
    "....gp.", "...g.l.", "...g.p.", "..gg...", ".plg...", ".p.g...", "...g...",
};
constexpr int kVineCell = 2;
constexpr int kVineW = 7 * kVineCell;   // 14
constexpr int kVineH = 14 * kVineCell;  // 28

QFont labelFont()
{
    QFont f = Theme::mono(10);
    f.setCapitalization(QFont::AllUppercase);
    f.setLetterSpacing(QFont::AbsoluteSpacing, 0.3);
    return f;
}

// Icon font. Without an explicit family, Windows renders some symbols (★ ⚙ ✎ ☑)
// with the colour Segoe UI Emoji font, making them larger and different in style.
// So ask for monochrome symbol fonts explicitly; the first one found is used.
QFont iconFont()
{
    QFont f;
    f.setFamilies({QStringLiteral("Segoe UI Symbol"),     // Windows
                   QStringLiteral("Apple Symbols"),       // macOS
                   QStringLiteral("DejaVu Sans")});       // Linux
    f.setPixelSize(kIconPx);
    return f;
}

// U+FE0E (variation selector 15) after a symbol means "show as text, not as emoji".
QString textIcon(const char *utf8)
{
    return QString::fromUtf8(utf8) + QChar(0xFE0E);
}

// Draw one vine tile into a pixmap. mirrored is for the right edge.
QPixmap vineTile(const QColor &stem, bool mirrored)
{
    QPixmap pm(kVineW, kVineH);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    const QColor flower(0xD9, 0x8A, 0xA0);
    const QColor flowerLight(0xF2, 0xC2, 0xD2);
    for (int row = 0; row < 14; ++row) {
        for (int col = 0; col < 7; ++col) {
            const char c = kVine[row][col];
            if (c == '.')
                continue;
            const QColor &color = c == 'g' ? stem : c == 'p' ? flower : flowerLight;
            const int x = mirrored ? (6 - col) : col;
            p.fillRect(x * kVineCell, row * kVineCell, kVineCell, kVineCell, color);
        }
    }
    return pm;
}

} // namespace

// ======================= NavButton =======================

NavButton::NavButton(Page page, QWidget *parent)
    : QAbstractButton(parent)
    , m_page(page)
    , m_icon(textIcon(pageInfo(page).icon))
    , m_label(QString::fromUtf8(pageInfo(page).title))
{
    setObjectName(QStringLiteral("nav_") + QLatin1String(pageInfo(page).key));  // and our GUI tests by this one
    measure();
}

NavButton::NavButton(const QString &sectionId, const QString &icon, const QString &name, QWidget *parent)
    : QAbstractButton(parent)
    , m_page(Page::Count)
    , m_sectionId(sectionId)
    , m_icon(icon + QChar(0xFE0E))
    , m_label(name)
{
    setObjectName(QStringLiteral("nav_section_") + sectionId);
    measure();
}

void NavButton::measure()
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::TabFocus);
    setAccessibleName(m_label);   // screen readers and external tests find the button by this name
    const QFontMetrics label(labelFont());
    const QFontMetrics icon(iconFont());
    m_labelW = label.horizontalAdvance(m_label.toUpper());
    if (!m_sectionId.isEmpty())
        m_labelW = qMin(m_labelW, 150);   // a long custom section name gets "…"
    m_labelH = label.height();
    m_iconW = icon.horizontalAdvance(m_icon);
}

void NavButton::setVerticalLook(bool vertical)
{
    if (m_vertical == vertical)
        return;
    m_vertical = vertical;
    updateGeometry();
    update();
}

QSize NavButton::sizeHint() const
{
    if (m_vertical)
        return {qMax(m_labelW, m_iconW) + 8, 12 + kIconPx + 4 + m_labelH + 12};
    return {10 + m_iconW + 6 + m_labelW + 10, 8 + qMax(kIconPx, m_labelH) + 8};
}

void NavButton::paintEvent(QPaintEvent *)
{
    const Theme::Palette &pal = Theme::palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Background and border: accent when active, muted border on hover.
    const QRectF box = QRectF(rect()).adjusted(1, 1, -1, -1);
    if (isChecked()) {
        p.setPen(QPen(pal.accent, 2));
        p.setBrush(pal.activeBg);
        p.drawRoundedRect(box, 8, 8);
    } else if (m_hover || hasFocus()) {
        p.setPen(QPen(pal.hoverBorder, 2));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(box, 8, 8);
    }

    p.setPen(isChecked() ? pal.accent : pal.muted);
    if (m_vertical) {
        // Icon on top, label below, all centred.
        p.setFont(iconFont());
        p.drawText(QRect(0, 12, width(), kIconPx), Qt::AlignCenter, m_icon);
        p.setFont(labelFont());
        // A long custom section name doesn't fit the narrow column, so it is elided with "…".
        // Built-in labels (MOVIES/BOOKS) are chosen to fit and are not elided.
        const QString label = m_sectionId.isEmpty()
                                  ? m_label
                                  : p.fontMetrics().elidedText(m_label.toUpper(), Qt::ElideRight, width() - 4);
        p.drawText(QRect(0, 12 + kIconPx + 4, width(), height() - 12 - kIconPx - 4), Qt::AlignHCenter | Qt::AlignTop,
                   label);
    } else {
        // Icon on the left, label to its right.
        p.setFont(iconFont());
        p.drawText(QRect(10, 0, m_iconW, height()), Qt::AlignCenter, m_icon);
        p.setFont(labelFont());
        const QString label = m_sectionId.isEmpty() ? m_label
                                                    : p.fontMetrics().elidedText(m_label.toUpper(), Qt::ElideRight,
                                                                                 width() - m_iconW - 16);
        p.drawText(QRect(10 + m_iconW + 6, 0, width() - m_iconW - 16, height()), Qt::AlignVCenter | Qt::AlignLeft,
                   label);
    }
}

void NavButton::enterEvent(QEnterEvent *event)
{
    m_hover = true;
    update();
    QAbstractButton::enterEvent(event);
}

void NavButton::leaveEvent(QEvent *event)
{
    m_hover = false;
    update();
    QAbstractButton::leaveEvent(event);
}

// ======================= Sidebar =======================

Sidebar::Sidebar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("Sidebar"));
    for (int i = 0; i < kPageCount; ++i) {
        auto *button = new NavButton(static_cast<Page>(i), this);
        connect(button, &QAbstractButton::clicked, this, [this, button] {
            emit pageRequested(button->page());
        });
        m_buttons[i] = button;
    }
    setCurrent(Page::Home);
    setMode(Mode::Vertical);
}

void Sidebar::setMode(Mode mode)
{
    m_mode = mode;
    for (NavButton *b : ordered())
        b->setVerticalLook(mode == Mode::Vertical);

    if (mode == Mode::Vertical) {
        setFixedWidth(kVerticalWidth + 2 * kMargin);
        setFixedHeight(doLayout(width(), true));
    } else {
        // The window sets the width; height is computed in resizeEvent from the row count.
        setMinimumWidth(0);
        setMaximumWidth(QWIDGETSIZE_MAX);
        setFixedHeight(doLayout(qMax(width(), 200), true));
    }
    updateGeometry();
    update();
}

void Sidebar::setCurrent(Page page)
{
    for (NavButton *b : m_buttons)
        b->setChecked(b->page() == page);
    for (NavButton *b : std::as_const(m_sectionButtons))
        b->setChecked(false);
}

void Sidebar::setCurrentSection(const QString &sectionId)
{
    for (NavButton *b : m_buttons)
        b->setChecked(false);
    for (NavButton *b : std::as_const(m_sectionButtons))
        b->setChecked(b->sectionId() == sectionId);
}

void Sidebar::setHidden(Page page, bool hidden)
{
    m_buttons[static_cast<int>(page)]->setVisible(!hidden);
    relayout();
}

void Sidebar::setSections(const QList<SectionButton> &sections)
{
    QString checked;
    for (NavButton *b : std::as_const(m_sectionButtons)) {
        if (b->isChecked())
            checked = b->sectionId();
        b->hide();
        b->deleteLater();   // the button may have caused this change itself, so delete it after the signal
    }
    m_sectionButtons.clear();
    for (const SectionButton &sec : sections) {
        auto *button = new NavButton(sec.id, sec.icon, sec.name, this);
        button->setVerticalLook(m_mode == Mode::Vertical);
        button->setChecked(sec.id == checked);
        const QString id = sec.id;
        connect(button, &QAbstractButton::clicked, this, [this, id] { emit sectionRequested(id); });
        button->show();
        m_sectionButtons.append(button);
    }
    relayout();
}

QList<NavButton *> Sidebar::ordered() const
{
    QList<NavButton *> out;
    out.reserve(kPageCount + m_sectionButtons.size());
    for (NavButton *b : m_buttons) {
        if (b->page() == Page::Settings)
            out.append(m_sectionButtons);
        out.append(b);
    }
    return out;
}

void Sidebar::relayout()
{
    setFixedHeight(doLayout(m_mode == Mode::Vertical ? width() : qMax(width(), 200), true));
    updateGeometry();
}

QSize Sidebar::sizeHint() const
{
    const int w = m_mode == Mode::Vertical ? kVerticalWidth + 2 * kMargin : 400;
    return {w, doLayout(w, false)};
}

void Sidebar::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    const int h = doLayout(event->size().width(), true);
    if (m_mode == Mode::Horizontal && h != height())
        setFixedHeight(h);   // width changed → buttons may wrap into a different number of rows
}

int Sidebar::doLayout(int width, bool apply) const
{
    const int inset = kMargin + kBorder;

    if (m_mode == Mode::Vertical) {
        const int x = inset + 22;
        const int w = width - 2 * x;
        int y = inset + 16;
        for (NavButton *b : ordered()) {
            if (b->isHidden())
                continue;
            const int h = b->sizeHint().height();
            if (apply)
                b->setGeometry(x, y, w, h);
            y += h + kGap;
        }
        return y - kGap + 16 + inset;
    }

    // Horizontal: wrap buttons into rows, each row centred.
    const int left = inset + 10;
    const int available = qMax(1, width - 2 * left);
    int y = inset + 10;
    QList<NavButton *> row;
    int rowWidth = 0;
    int rowHeight = 0;

    auto placeRow = [&] {
        if (row.isEmpty())
            return;
        int x = left + (available - rowWidth) / 2;
        for (NavButton *b : row) {
            const QSize s = b->sizeHint();
            if (apply)
                b->setGeometry(x, y, s.width(), rowHeight);
            x += s.width() + kGap;
        }
        y += rowHeight + kGap;
        row.clear();
        rowWidth = 0;
        rowHeight = 0;
    };

    for (NavButton *b : ordered()) {
        if (b->isHidden())
            continue;
        const QSize s = b->sizeHint();
        const int needed = row.isEmpty() ? s.width() : rowWidth + kGap + s.width();
        if (needed > available && !row.isEmpty())
            placeRow();
        rowWidth = row.isEmpty() ? s.width() : rowWidth + kGap + s.width();
        rowHeight = qMax(rowHeight, s.height());
        row.append(b);
    }
    placeRow();
    return y - kGap + 10 + inset;
}

void Sidebar::paintEvent(QPaintEvent *)
{
    const Theme::Palette &pal = Theme::palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QRectF frame = QRectF(rect()).adjusted(kMargin, kMargin, -kMargin, -kMargin);

    // 1. Hard shadow offset 4 px right and down (like box-shadow in HTML).
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 102));
    p.drawRoundedRect(frame.translated(4, 4), kRadius, kRadius);

    // 2. Frame and background.
    p.setPen(QPen(pal.accentDark, kBorder));
    p.setBrush(pal.panel);
    const QRectF border = frame.adjusted(kBorder / 2.0, kBorder / 2.0, -kBorder / 2.0, -kBorder / 2.0);
    p.drawRoundedRect(border, kRadius, kRadius);

    // 3. Vines along the left and right edges. Tiles are drawn once and cached
    //    until the accent colour changes.
    if (m_vineColor != pal.accentDark) {
        m_vineColor = pal.accentDark;
        m_vineLeft = vineTile(m_vineColor, false);
        m_vineRight = vineTile(m_vineColor, true);
    }
    const QRectF inner = frame.adjusted(kBorder, kBorder, -kBorder, -kBorder);
    QPainterPath clip;
    clip.addRoundedRect(inner, kRadius - kBorder, kRadius - kBorder);
    p.save();
    p.setClipPath(clip);
    p.setOpacity(0.85);
    p.setRenderHint(QPainter::Antialiasing, false);
    const int top = int(inner.top());
    const int bottom = int(inner.bottom());
    const int leftX = int(inner.left()) + 4;
    const int rightX = int(inner.right()) - 4 - kVineW;
    for (int y = top; y < bottom; y += kVineH) {
        p.drawPixmap(leftX, y, m_vineLeft);
        p.drawPixmap(rightX, y, m_vineRight);
    }
    p.restore();

    // 4. Accent-coloured pixel corners, slightly outside the frame.
    p.setRenderHint(QPainter::Antialiasing, false);
    p.setBrush(pal.accent);
    p.setPen(Qt::NoPen);
    const int l = int(frame.left()) - 3, t = int(frame.top()) - 3;
    const int r = int(frame.right()) + 3, b = int(frame.bottom()) + 3;
    constexpr int len = 10, th = 2;
    p.drawRect(l, t, len, th);           p.drawRect(l, t, th, len);            // top left
    p.drawRect(r - len, t, len, th);     p.drawRect(r - th, t, th, len);       // top right
    p.drawRect(l, b - th, len, th);      p.drawRect(l, b - len, th, len);      // bottom left
    p.drawRect(r - len, b - th, len, th); p.drawRect(r - th, b - len, th, len); // bottom right
}

} // namespace compass
