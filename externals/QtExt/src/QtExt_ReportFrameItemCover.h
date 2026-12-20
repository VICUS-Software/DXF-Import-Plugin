#ifndef QtExt_ReportFrameItemCoverH
#define QtExt_ReportFrameItemCoverH

#include <QCoreApplication>
#include <QFont>
#include <QImage>
#include <QMarginsF>

#include "QtExt_global.h"
#include "QtExt_ReportFrameItemBase.h"
#include "QtExt_ReportTitlePage.h"

namespace QtExt {

/*! The printed cover page of a report, painted as one item.

	A band in the primary colour across the top of the sheet carries the logo (the customer's where one is set,
	otherwise ours), the kind of report, the title and the subtitle. The figure stands on the lower edge of the band, half on it and half on the white page. Below it
	follow the project, the result line of a check and the facts of the report in a ruled grid that closes the
	page.

	Everything is laid out in millimetres of the sheet, so the cover looks the same on every paint device.

	An export gets the same cover as a description, see appendSemanticBlocks(): a document that reflows
	cannot be painted onto, so the exporter rebuilds the cover with the means of its format.
*/
class QtExt_EXPORT ReportFrameItemCover : public ReportFrameItemBase {
	Q_DECLARE_TR_FUNCTIONS(ReportFrameItemCover)
public:
	/*! C'tor.
		\param content What the cover shows; copied, the pixmaps it points to must outlive the item.
		\param width Width of the printable area in device pixels.
		\param height Height of the cover in device pixels, footer strip included.
		\param scale Device pixels per millimetre.
		\param margins Page margins in device pixels; the band bleeds into them.
		\param font Font of the report; the cover sets its own sizes.
	*/
	ReportFrameItemCover(QPaintDevice * paintDevice, const TitlePageContent & content, double width, double height,
						 double scale, const QMarginsF & margins, const QFont & font);

	void setCurrentRect() override;

	void drawItem(QPainter * painter, QPointF & pos) override;

	/*! Appends the cover for an export: a text block with the title block as HTML that carries the whole
		cover as a SemanticCoverBand, and the customer logo and the figure as image blocks marked as part of
		it. An exporter that builds the cover from the description skips the image blocks, one that does
		not prints the three blocks as they are.
	*/
	void appendSemanticBlocks(std::vector<SemanticBlock> & blocks) const override;

private:
	/*! The cover described for an export, see SemanticCoverBand. */
	SemanticCoverBand coverDescription() const;

	TitlePageContent	m_content;
	double				m_height;
	double				m_scale;
	QMarginsF			m_margins;
	QFont				m_font;
	/*! The figure with a transparent background, see the c'tor. */
	QImage				m_figure;
};

} // namespace QtExt

#endif // QtExt_ReportFrameItemCoverH
