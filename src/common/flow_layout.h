#pragma once

// Header-only wrapping layout for toolbars and button rows inside dock panels.
// Allows narrow side docks to wrap controls across lines instead of forcing a
// wide horizontal minimum size.

#include <QLayout>
#include <QLayoutItem>
#include <QList>
#include <QMargins>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QStyle>
#include <QWidget>

#include <algorithm>

namespace vedit::common {

class FlowLayout final : public QLayout {
public:
    explicit FlowLayout(QWidget *parent = nullptr, int margin = -1, int hSpacing = -1,
                        int vSpacing = -1)
        : QLayout(parent)
        , hSpace_(hSpacing)
        , vSpace_(vSpacing)
    {
        if (margin >= 0) {
            setContentsMargins(margin, margin, margin, margin);
        }
    }

    ~FlowLayout() override
    {
        QLayoutItem *item = nullptr;
        while ((item = takeAt(0)) != nullptr) {
            delete item;
        }
    }

    void addItem(QLayoutItem *item) override
    {
        items_.append(item);
    }

    int horizontalSpacing() const
    {
        if (hSpace_ >= 0) {
            return hSpace_;
        }
        return smartSpacing(QStyle::PM_LayoutHorizontalSpacing);
    }

    int verticalSpacing() const
    {
        if (vSpace_ >= 0) {
            return vSpace_;
        }
        return smartSpacing(QStyle::PM_LayoutVerticalSpacing);
    }

    Qt::Orientations expandingDirections() const override
    {
        return {};
    }

    bool hasHeightForWidth() const override
    {
        return true;
    }

    int heightForWidth(int width) const override
    {
        return doLayout(QRect(0, 0, width, 0), true);
    }

    int count() const override
    {
        return static_cast<int>(items_.size());
    }

    QLayoutItem *itemAt(int index) const override
    {
        return items_.value(index, nullptr);
    }

    QSize minimumSize() const override
    {
        QSize size;
        for (const QLayoutItem *item : items_) {
            if (item == nullptr || item->isEmpty()) {
                continue;
            }
            size = size.expandedTo(item->minimumSize());
        }
        const QMargins margins = contentsMargins();
        if (!size.isEmpty()) {
            size += QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
        }
        return size;
    }

    void setGeometry(const QRect &rect) override
    {
        QLayout::setGeometry(rect);
        doLayout(rect, false);
    }

    QSize sizeHint() const override
    {
        int totalWidth = 0;
        int maxHeight = 0;
        int visibleCount = 0;
        const int spaceX = std::max(0, horizontalSpacing());
        for (const QLayoutItem *item : items_) {
            if (item == nullptr || item->isEmpty()) {
                continue;
            }
            const QSize hint = item->sizeHint();
            if (visibleCount > 0) {
                totalWidth += spaceX;
            }
            totalWidth += hint.width();
            maxHeight = std::max(maxHeight, hint.height());
            ++visibleCount;
        }
        if (visibleCount == 0) {
            return {};
        }
        const QMargins margins = contentsMargins();
        return QSize(totalWidth + margins.left() + margins.right(),
                     maxHeight + margins.top() + margins.bottom());
    }

    QLayoutItem *takeAt(int index) override
    {
        if (index >= 0 && index < items_.size()) {
            return items_.takeAt(index);
        }
        return nullptr;
    }

private:
    int doLayout(const QRect &rect, bool testOnly) const
    {
        const QMargins margins = contentsMargins();
        const QRect effective = rect.adjusted(margins.left(), margins.top(),
                                              -margins.right(), -margins.bottom());
        int x = effective.x();
        int y = effective.y();
        int lineHeight = 0;
        bool hasVisible = false;

        for (QLayoutItem *item : items_) {
            if (item == nullptr || item->isEmpty()) {
                continue;
            }
            hasVisible = true;
            const QWidget *wid = item->widget();
            int spaceX = horizontalSpacing();
            if (spaceX == -1 && wid != nullptr) {
                spaceX = wid->style()->layoutSpacing(QSizePolicy::PushButton,
                                                     QSizePolicy::PushButton, Qt::Horizontal);
            }
            spaceX = std::max(0, spaceX);
            int spaceY = verticalSpacing();
            if (spaceY == -1 && wid != nullptr) {
                spaceY = wid->style()->layoutSpacing(QSizePolicy::PushButton,
                                                     QSizePolicy::PushButton, Qt::Vertical);
            }
            spaceY = std::max(0, spaceY);

            const QSize hint = item->sizeHint();
            const int availWidth = std::max(0, effective.width());
            // Clamp overly wide items to the available row width only when they
            // start a new line, so labels/inputs never push past the viewport.
            int itemWidth = hint.width();
            if (x > effective.x() && x + itemWidth > effective.right() + 1) {
                x = effective.x();
                y += lineHeight + spaceY;
                lineHeight = 0;
            }
            if (availWidth > 0 && itemWidth > availWidth && item->expandingDirections().testFlag(Qt::Horizontal)) {
                itemWidth = availWidth;
            }
            if (!testOnly) {
                item->setGeometry(QRect(QPoint(x, y), QSize(itemWidth, hint.height())));
            }
            x += itemWidth + spaceX;
            lineHeight = std::max(lineHeight, hint.height());
        }
        if (!hasVisible) {
            return 0;
        }
        return y + lineHeight - rect.y() + margins.bottom();
    }

    int smartSpacing(QStyle::PixelMetric pm) const
    {
        QObject *parentObj = parent();
        if (parentObj == nullptr) {
            return -1;
        }
        if (parentObj->isWidgetType()) {
            auto *pw = static_cast<QWidget *>(parentObj);
            return pw->style()->pixelMetric(pm, nullptr, pw);
        }
        return static_cast<QLayout *>(parentObj)->spacing();
    }

    QList<QLayoutItem *> items_;
    int hSpace_ = -1;
    int vSpace_ = -1;
};

} // namespace vedit::common
