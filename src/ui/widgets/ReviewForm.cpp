// ReviewForm.cpp

#include "ReviewForm.h"

#include "AutoTextEdit.h"
#include "Chips.h"
#include "Kit.h"
#include "core/ImageStore.h"

#include <QBoxLayout>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QToolButton>

namespace compass {

namespace {

QString coverPrompt(ReviewLogic::Kind kind)
{
    return kind == ReviewLogic::Kind::Games ? QStringLiteral("choose an image") : QStringLiteral("choose a poster/cover");
}

} // namespace

ReviewForm::ReviewForm(ReviewLogic::Kind kind, const QString &imagesDir, QWidget *parent)
    : QWidget(parent)
    , m_kind(kind)
    , m_imagesDir(imagesDir)
{
    const bool media = kind == ReviewLogic::Kind::Media;
    m_title = Kit::lineEdit(media ? QStringLiteral("title…") : QStringLiteral("game title…"), this);
    m_genre = Kit::lineEdit(QStringLiteral("genre (optional)…"), this);
    connect(m_title, &QLineEdit::textChanged, this, &ReviewForm::updateSaveButton);

    if (media) {
        m_types = new ChipRow(this);
        for (std::string_view t : ReviewLogic::kMediaTypes) {
            const QString id = QString::fromLatin1(t.data(), qsizetype(t.size()));
            m_types->addChip(id, id);
        }
        m_types->setSelected(QStringLiteral("movie"));
    }

    // Cover: a button showing the chosen file name and a "remove" cross.
    m_coverButton = new QPushButton(coverPrompt(kind), this);
    m_coverButton->setObjectName(QStringLiteral("FileButton"));
    m_coverButton->setCursor(Qt::PointingHandCursor);
    connect(m_coverButton, &QPushButton::clicked, this, &ReviewForm::chooseCover);
    m_coverClear = Kit::actionButton(QStringLiteral("✕"), QStringLiteral("remove image"), this);
    m_coverClear->hide();
    connect(m_coverClear, &QToolButton::clicked, this, [this] { setCoverFile(QString()); });

    m_scores = new ChipRow(this);
    m_scores->setCompact(true);
    for (int n = 1; n <= 10; ++n)
        m_scores->addChip(QString::number(n), QString::number(n));
    connect(m_scores, &ChipRow::selectionChanged, this, &ReviewForm::updateSaveButton);

    m_liked = new AutoTextEdit(QStringLiteral("what you liked…"), 2, this);
    m_disliked = new AutoTextEdit(QStringLiteral("what you didn't like…"), 2, this);
    m_review = new AutoTextEdit(QStringLiteral("more details, if you like…"), 3, this);

    m_error = new QLabel(this);
    m_error->setObjectName(QStringLiteral("ErrorText"));
    m_error->hide();

    m_save = Kit::primaryButton(QStringLiteral("save"), this);
    m_save->setEnabled(false);
    connect(m_save, &QPushButton::clicked, this, &ReviewForm::submit);

    auto *cover = new QHBoxLayout;
    cover->setSpacing(6);
    cover->addWidget(m_coverButton, 1);
    cover->addWidget(m_coverClear);

    auto *f = new QVBoxLayout(this);
    f->setContentsMargins(0, 0, 0, 0);
    f->setSpacing(10);
    f->addWidget(m_title);
    f->addWidget(m_genre);
    if (m_types)
        f->addWidget(m_types);
    f->addLayout(cover);
    f->addSpacing(4);
    f->addWidget(Kit::fieldLabel(QStringLiteral("score"), this));
    f->addWidget(m_scores);
    f->addWidget(Kit::fieldLabel(QStringLiteral("liked"), this));
    f->addWidget(m_liked);
    f->addWidget(Kit::fieldLabel(QStringLiteral("disliked"), this));
    f->addWidget(m_disliked);
    f->addWidget(Kit::fieldLabel(QStringLiteral("review"), this));
    f->addWidget(m_review);
    f->addWidget(m_error);
    f->addSpacing(2);
    f->addWidget(m_save, 0, Qt::AlignLeft);
}

void ReviewForm::chooseCover()
{
    const QString start = m_coverPath.isEmpty()
                              ? QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
                              : QFileInfo(m_coverPath).absolutePath();
    const QString path = QFileDialog::getOpenFileName(this, coverPrompt(m_kind), start,
                                                      QStringLiteral("Images (*.png *.jpg *.jpeg *.webp *.bmp *.gif)"));
    if (!path.isEmpty())
        setCoverFile(path);
}

void ReviewForm::setCoverFile(const QString &path)
{
    m_coverPath = path;
    m_coverButton->setText(path.isEmpty() ? coverPrompt(m_kind) : QFileInfo(path).fileName());
    m_coverButton->setProperty("chosen", !path.isEmpty());
    Kit::repolish(m_coverButton);
    m_coverClear->setVisible(!path.isEmpty());
    m_error->hide();
}

void ReviewForm::updateSaveButton()
{
    m_save->setEnabled(!m_title->text().trimmed().isEmpty() && !m_scores->selected().isEmpty());
}

void ReviewForm::submit()
{
    ReviewLogic::Draft d;
    d.title = m_title->text();
    d.score = m_scores->selected().toInt();
    if (d.title.trimmed().isEmpty() || d.score == 0)
        return;
    if (!m_coverPath.isEmpty()) {
        d.image = ImageStore::importFile(m_coverPath, m_imagesDir);
        if (d.image.isEmpty()) {
            // Keep the form: another file can be chosen, or the image removed and saved without it.
            m_error->setText(QStringLiteral("couldn't read this image, choose another one or remove it"));
            m_error->show();
            return;
        }
    }
    d.genre = m_genre->text();
    d.type = m_types ? m_types->selected() : QString();
    d.liked = m_liked->toPlainText();
    d.disliked = m_disliked->toPlainText();
    d.review = m_review->toPlainText();
    emit submitted(d);
    reset();
}

void ReviewForm::reset()
{
    m_title->clear();
    m_genre->clear();
    m_scores->setSelected(QString());
    m_liked->clear();
    m_disliked->clear();
    m_review->clear();
    setCoverFile(QString());
    updateSaveButton();
}

} // namespace compass
