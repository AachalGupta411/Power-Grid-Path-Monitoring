#pragma once

#include <QGraphicsView>

// Graphics view that zooms with the wheel and can fit the whole scene
// into the widget once the view actually has a size.
class ZoomView : public QGraphicsView {
public:
    explicit ZoomView(QWidget* parent = nullptr);

    // Fit as soon as the viewport is large enough. Retries after layout.
    void requestFit();
    // Fit immediately, used by the Fit to view button.
    void fitNow();

protected:
    void wheelEvent(QWheelEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    bool tryFit();

    bool needsFit_ = true;
};
