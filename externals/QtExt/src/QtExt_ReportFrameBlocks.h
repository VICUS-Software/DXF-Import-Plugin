#ifndef QtExt_ReportFrameBlocksH
#define QtExt_ReportFrameBlocksH

#include <memory>
#include <vector>

#include <QStringList>

#include "QtExt_global.h"
#include "QtExt_ReportFrameBase.h"
#include "QtExt_ReportFrameItemFigure.h"
#include "QtExt_Table.h"
#include "QtExt_TextFrame.h"

namespace QtExt {

/*! Base of report frames that build their content from blocks: keeps the text frames and tables its items
	point to and adds headings, text, tables and figures in the rhythm of ReportStyle.
*/
class QtExt_EXPORT ReportFrameBlocks : public ReportFrameBase {
public:
	ReportFrameBlocks(Report * report, QTextDocument * textDocument);

	/*! Fills \a table as ruled list of labels and values without header and stripes. Public, so that reports
		whose frames are not built from blocks draw the same lists. */
	static void keyValueTable(Table & table, const std::vector<QStringList> & rows, double width,
							  double labelShare);

	/*! Grey small print. */
	static QString note(const QString & html);

protected:
	/*! Removes all items, text frames and tables; first call of every update(). */
	void clearBlocks();

	/*! Adds a text; a heading stays with the block below it, a page may only end after body text. */
	void addText(const QString & html, ReportStyle::BlockRole role, QPaintDevice * paintDevice, double width);

	/*! A new table owned by this frame. */
	Table & newTable();

	/*! Adds \a table at \a width. */
	void addTable(Table & table, QPaintDevice * paintDevice, double width, bool canPageBreakAfter = true);

	/*! Adds a figure of \a unitHeight drawing units, see ReportFrameItemFigure. */
	void addFigure(double unitHeight, const ReportFrameItemFigure::PaintFunction & paint,
				   QPaintDevice * paintDevice, double width,
				   ReportStyle::BlockRole role = ReportStyle::BR_Figure, bool canPageBreakAfter = true);

private:
	std::vector<std::unique_ptr<TextFrame> >	m_texts;
	std::vector<std::unique_ptr<Table> >		m_tables;
};

} // namespace QtExt

#endif // QtExt_ReportFrameBlocksH
