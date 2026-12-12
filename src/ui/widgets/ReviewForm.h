// ReviewForm.h — the new review form: title, genre, (type), cover, score, liked / disliked / review.
//
// One form for games and media; media adds a type row.
// "save" is enabled only when there is a title and a score.
// The cover is copied into images/ on save, not when the file is chosen:
// if you change your mind and leave, no stray image remains in the folder.

#pragma once

#include "core/ReviewLogic.h"

#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;
class QToolButton;

namespace compass {

class AutoTextEdit;
class ChipRow;

class ReviewForm : public QWidget
{
    Q_OBJECT

public:
    ReviewForm(ReviewLogic::Kind kind, const QString &imagesDir, QWidget *parent = nullptr);

    // Choose a cover (the button opens a file dialog and calls this; tests call it directly).
    void setCoverFile(const QString &path);
    QString coverFile() const { return m_coverPath; }

    QLineEdit *titleEdit() const { return m_title; }
    QLineEdit *genreEdit() const { return m_genre; }
    ChipRow *types() const { return m_types; }
    ChipRow *scores() const { return m_scores; }
    AutoTextEdit *likedEdit() const { return m_liked; }
    AutoTextEdit *dislikedEdit() const { return m_disliked; }
    AutoTextEdit *reviewEdit() const { return m_review; }
    QPushButton *saveButton() const { return m_save; }

signals:
    void submitted(const ReviewLogic::Draft &draft);

private:
    void chooseCover();
    void updateSaveButton();
    void submit();
    void reset();

    ReviewLogic::Kind m_kind;
    QString m_imagesDir;
    QString m_coverPath;

    QLineEdit *m_title;
    QLineEdit *m_genre;
    ChipRow *m_types = nullptr;
    QPushButton *m_coverButton;
    QToolButton *m_coverClear;
    ChipRow *m_scores;
    AutoTextEdit *m_liked;
    AutoTextEdit *m_disliked;
    AutoTextEdit *m_review;
    QLabel *m_error;
    QPushButton *m_save;
};

} // namespace compass
