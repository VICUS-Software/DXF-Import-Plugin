#ifndef QtExt_ReportFrameItemFigureH
#define QtExt_ReportFrameItemFigureH

#include <functional>

#include "QtExt_global.h"
#include "QtExt_ReportFrameItemBase.h"

namespace QtExt {

/*! Report item that paints a figure as vector graphics.

	The painter handed to the paint function is moved to the top left corner of the item and scaled so that
	the item is \a unitWidth units wide; the function draws in these units. Figures that share a unit width
	share one scale of type and stroke.
*/
class QtExt_EXPORT ReportFrameItemFigure : public ReportFrameItemBase {
public:
	/*! Paint function, draws into a coordinate system of the unit width of the item. */
	typedef std::function<void(QPainter &)>		PaintFunction;

	/*! Default unit width of a figure that spans the text column. */
	static const double UNITS;

	/*! C'tor.
		\param width Width of the item in device pixels.
		\param unitHeight Height of the item in drawing units.
		\param unitWidth Width of the item in drawing units; a narrow item drawn in fewer units keeps the text
			size of the full width figures.
	*/
	ReportFrameItemFigure(QPaintDevice * paintDevice, double width, double unitHeight, const PaintFunction & paint,
						  double spaceAfter = 0, double spaceBefore = 0, bool canPageBreakAfter = true,
						  double unitWidth = 0);

	void setCurrentRect() override;

	void drawItem(QPainter * painter, QPointF & pos) override;

	/*! Appends the figure as a raster, painted by drawItem() itself. */
	void appendSemanticBlocks(std::vector<SemanticBlock> & blocks) const override;

private:
	double				m_unitHeight;
	double				m_unitWidth;
	PaintFunction		m_paint;
};

} // namespace QtExt

#endif // QtExt_ReportFrameItemFigureH
