/*	QtExt - Qt-based utility classes and functions (extends Qt library)

	Copyright (c) 2014-today, Institut für Bauklimatik, TU Dresden, Germany

	Primary authors:
	  Heiko Fechner    <heiko.fechner -[at]- tu-dresden.de>
	  Andreas Nicolai

	This program is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program.  If not, see <http://www.gnu.org/licenses/>.

	Dieses Programm ist Freie Software: Sie können es unter den Bedingungen
	der GNU General Public License, wie von der Free Software Foundation,
	Version 3 der Lizenz oder (nach Ihrer Wahl) jeder neueren
	veröffentlichten Version, weiter verteilen und/oder modifizieren.

	Dieses Programm wird in der Hoffnung bereitgestellt, dass es nützlich sein wird, jedoch
	OHNE JEDE GEWÄHR,; sogar ohne die implizite
	Gewähr der MARKTFÄHIGKEIT oder EIGNUNG FÜR EINEN BESTIMMTEN ZWECK.
	Siehe die GNU General Public License für weitere Einzelheiten.

	Sie sollten eine Kopie der GNU General Public License zusammen mit diesem
	Programm erhalten haben. Wenn nicht, siehe <https://www.gnu.org/licenses/>.
*/

#ifndef QtExt_ReportFrameItemConstructionViewH
#define QtExt_ReportFrameItemConstructionViewH

#include "QtExt_global.h"
#include "QtExt_ReportFrameItemBase.h"
#include "QtExt_ConstructionGraphicsSceneBase.h"

namespace QtExt {

/*! Setup data for a 1D construction view exported in reports. */
struct QtExt_EXPORT ConstructionViewSetup1D {
	QVector<ConstructionLayer>								m_layers;		///< Construction layers to render.
	QString													m_leftBottomLabel;	///< Label shown at the lower-left corner.
	QString													m_rightTopLabel;	///< Label shown at the upper-right corner.
	int														m_visibleItems = QtExt::ConstructionGraphicsSceneBase::VI_All;	///< Visibility flags for scene items.
	double													m_height = -1;	///< Explicit item height, or negative for auto height.
	double													m_resolution = 30;	///< Scene resolution factor.
	QColor													m_backgroundColor = Qt::white;	///< Scene background color.
	QVector<QtExt::ConstructionGraphicsSceneBase::LineMarker>	m_lineMarker;	///< Line markers shown in the scene.
	QtExt::ConstructionGraphicsSceneBase::AreaMarker			m_areaMarker;	///< Optional highlighted area marker.
};

/*! Report frame item rendering a 1D construction view. */
class QtExt_EXPORT ReportFrameItemConstructionView : public QtExt::ReportFrameItemBase
{
public:
	/*! Constructor.
		\param constructionView Setup data describing the rendered construction view.
		\param paintDevice Paint device used for geometry calculations.
		\param width Available item width.
		\param horizontal If true the scene is rendered horizontally.
		\param spaceAfter Space inserted after the item.
		\param spaceBefore Space inserted before the item.
		\param canPageBreakAfter If true a page break may follow this item.
	*/
	ReportFrameItemConstructionView(const ConstructionViewSetup1D& constructionView, QPaintDevice* paintDevice, double width, bool horizontal,
									double spaceAfter = 0, double spaceBefore = 0, bool canPageBreakAfter = false);

	/*! Destructor. */
	~ReportFrameItemConstructionView();

	/*! Create a surrounding rect based on the current settings and the given paintDevice and width.
		This base version create a rect with the whole width and the height based on space before and after.
	*/
	virtual void setCurrentRect() override;

	/*! Draw the item with the given painter at the given position and set the position for the next item.*/
	virtual void drawItem(QPainter* painter, QPointF& pos) override;

	/*! Append semantic figure payload for export.*/
	virtual void appendSemanticBlocks(std::vector<SemanticBlock> & blocks) const override;

private:
	ConstructionGraphicsSceneBase*	m_constructionScene;	///< Scene rendering the construction view.
};

} // namespace QtExt

#endif // QtExt_ReportFrameItemConstructionViewH
