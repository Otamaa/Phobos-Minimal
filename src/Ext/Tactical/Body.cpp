#include "Body.h"

#include <Ext/Super/Body.h>
#include <Ext/Techno/Body.h>
#include <Ext/TechnoType/Body.h>
#include <Ext/Scenario/Body.h>
#include <Ext/CaptureManager/Body.h>
#include <Ext/Building/Body.h>

#include <Utilities/Macro.h>
#include <Utilities/Cast.h>
#include <Utilities/Patch.h>

#include <Commands/ToggleSuperTimers.h>
#include <Commands/ShowTeamLeader.h>

#include <FPSCounter.h>
#include <AirstrikeClass.h>
#include <LineTrail.h>
#include <LightSourceClass.h>
#include <TeamClass.h>
#include <IonBlastClass.h>
#include <RadBeam.h>
#include <VeinholeMonsterClass.h>
#include <TextDrawing.h>
#include <SpotlightClass.h>
#include <PlanningTokenClass.h>
#include <BeaconManagerClass.h>
#include <HouseClass.h>
#include <Unsorted.h>
#include <AircraftClass.h>
#include <InfantryClass.h>
#include <BuildingClass.h>
#include <UnitClass.h>

#include <New/Entity/FlyingStrings.h>
#include <New/Entity/ZoomManager.h>

#include <New/ChoiceBox/Entities/Base/MapChoiceBoxClass.h>
#include <New/ChoiceBox/Types/ChoiceBoxTypeClass.h>

#include <New/TextBox/Entities/Base/MapTextBoxClass.h>
#include <New/TextBox/Types/TextBoxTypeClass.h>

#include <Phobos.h>

enum class CollisionBoxShape : BYTE{
	Rectangle,
	Diamond,      // Isometric diamond
	Ellipse,
	Circle
};

void NOINLINE DrawRectangle(DSurface* surface, RectangleStruct& clip,
							   Point2D& center, int width, int height,
							   unsigned short color)
{
	const int halfW = width / 2;
	const int halfH = height / 2;

	Point2D topLeft = { center.X - halfW, center.Y - halfH };
	Point2D topRight = { center.X + halfW, center.Y - halfH };
	Point2D bottomLeft = { center.X - halfW, center.Y + halfH };
	Point2D bottomRight = { center.X + halfW, center.Y + halfH };

	surface->Draw_Line_Rect(clip, topLeft, topRight, color);
	surface->Draw_Line_Rect(clip, topRight, bottomRight, color);
	surface->Draw_Line_Rect(clip, bottomRight, bottomLeft, color);
	surface->Draw_Line_Rect(clip, bottomLeft, topLeft, color);
}

void DrawDiamond(DSurface* surface, RectangleStruct& clip,
							 Point2D& center, int width, int height,
							 unsigned short color)
{
	const int halfW = width / 2;
	const int halfH = height / 2;

	Point2D top = { center.X,         center.Y - halfH };
	Point2D right = { center.X + halfW, center.Y };
	Point2D bottom = { center.X,         center.Y + halfH };
	Point2D left = { center.X - halfW, center.Y };

	surface->Draw_Line_Rect(clip, top, right, color);
	surface->Draw_Line_Rect(clip, right, bottom, color);
	surface->Draw_Line_Rect(clip, bottom, left, color);
	surface->Draw_Line_Rect(clip, left, top, color);
}

void DrawEllipse(DSurface* surface, RectangleStruct& clip,
							 Point2D& center, int width, int height,
							 unsigned short color)
{
	surface->Draw_Ellipse(center, width / 2, height / 2, clip, color);
}

void NOINLINE DrawCenterCross(DSurface* surface, RectangleStruct& clip, Point2D& center)
{
	unsigned short white = (unsigned short)DSurface::Build_Hicolor_Pixel_RGB(255, 255, 255);

	// Small cross for visibility
	Point2D _c1_start { center.X - 2, center.Y };
	Point2D _c1_end { center.X + 2, center.Y };
	surface->Draw_Line_Rect(clip, _c1_start, _c1_end, white);

	Point2D _c2_start { center.X, center.Y - 2 };
	Point2D _c2_end { center.X, center.Y + 2 };
	surface->Draw_Line_Rect(clip, _c2_start, _c2_end, white);
}

void NOINLINE DrawArrowHead(DSurface* surface, RectangleStruct& bounds,
							 Point2D& from, Point2D& to, unsigned short color,
							 int arrowSize = 8)
{
	// Only draw if endpoint is on screen
	if (to.X < bounds.X || to.X >= bounds.X + bounds.Width ||
		to.Y < bounds.Y || to.Y >= bounds.Y + bounds.Height)
		return;

	float dx = (float)(to.X - from.X);
	float dy = (float)(to.Y - from.Y);
	float len = Math::sqrt(dx * dx + dy * dy);

	if (len < 1.0f)
		return;

	// Normalize
	dx /= len;
	dy /= len;

	// Arrow wings perpendicular to line
	float px = -dy;
	float py = dx;

	Point2D wing1 = {
		(int)(to.X - dx * arrowSize + px * arrowSize / 2),
		(int)(to.Y - dy * arrowSize + py * arrowSize / 2)
	};
	Point2D wing2 = {
		(int)(to.X - dx * arrowSize - px * arrowSize / 2),
		(int)(to.Y - dy * arrowSize - py * arrowSize / 2)
	};

	surface->Draw_Line_Rect(bounds, to, wing1, color);
	surface->Draw_Line_Rect(bounds, to, wing2, color);
}

void NOINLINE DrawDestinationLine(FootClass* obj, DSurface* surface,
								   RectangleStruct& bounds, Point2D& start,
								   unsigned short color)
{
	CoordStruct destCoords = CoordStruct::Empty;

	if (obj->Locomotor.GetInterfacePtr())
	{
		destCoords = obj->Locomotor->Destination();
	}

	if (destCoords.IsEmpty() && obj->Destination)
	{
		destCoords = obj->Destination->GetCoords();
	}

	if (destCoords.IsEmpty() || destCoords == obj->Location)
		return;

	// Just convert coordinates, don't check if visible
	Point2D end = TacticalClass::Instance->CoordsToView(destCoords);

	end.X += bounds.X;
	end.Y += bounds.Y;

	// Draw line - clipping handled by Draw_Line_Rect
	surface->Draw_Line_Rect(bounds, start, end, color);

	DrawArrowHead(surface, bounds, start, end, color, 10);

	// Only draw diamond marker if destination is on screen
	if (end.X >= bounds.X && end.X < bounds.X + bounds.Width &&
		end.Y >= bounds.Y && end.Y < bounds.Y + bounds.Height)
	{
		Point2D d1 = { end.X, end.Y - 5 };
		Point2D d2 = { end.X + 5, end.Y };
		Point2D d3 = { end.X, end.Y + 5 };
		Point2D d4 = { end.X - 5, end.Y };
		surface->Draw_Line_Rect(bounds, d1, d2, color);
		surface->Draw_Line_Rect(bounds, d2, d3, color);
		surface->Draw_Line_Rect(bounds, d3, d4, color);
		surface->Draw_Line_Rect(bounds, d4, d1, color);
	}
}

void NOINLINE DrawTargetLine(FootClass* obj, DSurface* surface,
							  RectangleStruct& bounds, Point2D& start,
							  unsigned short color)
{
	AbstractClass* target = obj->Target;
	if (!target)
		return;

	CoordStruct targetCoords = target->GetCoords();

	// Just convert coordinates, don't check if visible
	Point2D end = TacticalClass::Instance->CoordsToView(targetCoords);
	end.X += bounds.X;
	end.Y += bounds.Y;

	// Draw line - clipping is handled by Draw_Line_Rect
	surface->Draw_Line_Rect(bounds, start, end, color);

	DrawArrowHead(surface, bounds, start, end, color, 10);

	// Only draw X marker if target is on screen
	if (end.X >= bounds.X && end.X < bounds.X + bounds.Width &&
		end.Y >= bounds.Y && end.Y < bounds.Y + bounds.Height)
	{
		Point2D x1 = { end.X - 4, end.Y - 4 };
		Point2D x2 = { end.X + 4, end.Y + 4 };
		Point2D x3 = { end.X - 4, end.Y + 4 };
		Point2D x4 = { end.X + 4, end.Y - 4 };
		surface->Draw_Line_Rect(bounds, x1, x2, color);
		surface->Draw_Line_Rect(bounds, x3, x4, color);
	}
}

void NOINLINE DrawCollisionBox(FootClass* obj, DSurface* surface,
								  RectangleStruct& bounds, COLORREF color)
{
	auto tech_loc = obj->GetCoords();
	if (tech_loc.IsEmpty())
		return;

	unsigned short red = (unsigned short)DSurface::Build_Hicolor_Pixel_RGB(255, 0, 0);
	unsigned short yellow = (unsigned short)DSurface::Build_Hicolor_Pixel_RGB(255, 255, 0);

	// Convert world coords to screen
	auto [outClient, visible] = TacticalClass::Instance->GetCoordsToClientSituation(tech_loc);

	// Offset by viewport
	Point2D screen = outClient + Point2D(bounds.X, bounds.Y);

	//if (!obj->Spawned && !obj->InLimbo &&
	//	(!MapClass::Instance->IsWithinUsableArea(tech_loc) || !MapClass::Instance->CoordinatesLegal(CellClass::Coord2Cell(tech_loc))))
	//{
	//	Debug::FatalError("Something[%s] not spawned is outside area !", obj->GetTechnoType()->ID);
	//}

	// Draw target line with arrow (red)
	DrawTargetLine(obj, surface, bounds, screen, red);

	// Draw destination line with arrow (yellow)
	DrawDestinationLine(obj, surface, bounds, screen, yellow);

	if (!visible)
		return;

	// Get dimensions from type extension, or use defaults
	int width = 30;   // Default
	int height = 20;  // Default

	// The CENTER is visible, but box edges might not be!
	int left = screen.X - width / 2;
	int right = screen.X + width / 2;
	int top = screen.Y - height / 2;
	int bottom = screen.Y + height / 2;

	// Clamp to surface dimensions
	RectangleStruct surfaceRect = surface->Get_Rect();
	left = std::max(left, surfaceRect.X);
	right = std::min(right, surfaceRect.X + surfaceRect.Width);
	top = std::max(top, surfaceRect.Y);
	bottom = std::min(bottom, surfaceRect.Y + surfaceRect.Height);

	// Skip if degenerate
	if (left >= right || top >= bottom) return;

	CollisionBoxShape shape = CollisionBoxShape::Rectangle;

	// Draw based on shape
	switch (shape)
	{
	case CollisionBoxShape::Rectangle:
		DrawRectangle(surface, bounds, screen, width, height, (unsigned short)color);
		break;
	case CollisionBoxShape::Diamond:
		DrawDiamond(surface, bounds, screen, width, height, (unsigned short)color);
		break;
	case CollisionBoxShape::Ellipse:
		DrawEllipse(surface, bounds, screen, width, height, (unsigned short)color);
		break;
	case CollisionBoxShape::Circle:
		DrawEllipse(surface, bounds, screen, width, width / 2, (unsigned short)color);  // Circle in isometric
		break;
	default:
		break;
	}

	// Always draw center cross (white)
	DrawCenterCross(surface, bounds, screen);

}

template<typename T>
void NOINLINE Draws(COLORREF color, DSurface* pSurface , RectangleStruct& bounds) {
	unsigned short pixelColor = (unsigned short)DSurface::Build_Hicolor_Pixel_RGB(
		(color >> 16) & 0xFF,  // R
		(color >> 8) & 0xFF,   // G
		color & 0xFF           // B
	);

	T::Array->for_each([&](T* tech) {
		if (tech && tech->IsAlive && tech->IsOnMap && !tech->InLimbo)
			DrawCollisionBox(tech, pSurface, bounds, pixelColor);  // Green
	});
}


void NOINLINE FakeTacticalClass::DrawCollisionDebug()
{
	auto surface = DSurface::Temp();

	// Check if surface is valid and locked
	if (!surface)
		return;

	auto& bounds = DSurface::ViewBounds();

	// Units
	Draws<UnitClass>(0x00FF00, surface, bounds); // Green

	// Infantry
	Draws<InfantryClass>(0x00FFFF, surface, bounds); // Cyan

	// Aircraft
	Draws<AircraftClass>(0xFFFF00, surface, bounds); // Yellow
}

void NOINLINE DrawLines()
{
	auto surface = DSurface::Temp();

	Debug::Log("surface = %p\n", surface);

	if (!surface)
	{
		Debug::Log("Surface is NULL!\n");
		return;
	}

	Debug::Log("surface->Is_Locked() = %d\n", surface->Is_Locked());

	if (!surface->Is_Locked())
	{
		Debug::Log("Surface not locked!\n");
		return;
	}

	Debug::Log("Getting ViewBounds...\n");
	auto& bounds = DSurface::ViewBounds();
	Debug::Log("bounds: X=%d Y=%d W=%d H=%d\n", bounds.X, bounds.Y, bounds.Width, bounds.Height);

	Debug::Log("Converting color...\n");
	unsigned short green = (unsigned short)DSurface::Build_Hicolor_Pixel_RGB(0, 255, 0);
	Debug::Log("green = %04X\n", green);

	Debug::Log("Creating points...\n");
	Point2D p1 = { 100, 100 };
	Point2D p2 = { 200, 100 };
	Debug::Log("p1=(%d,%d) p2=(%d,%d)\n", p1.X, p1.Y, p2.X, p2.Y);

	Debug::Log("Calling Draw_Line_Rect...\n");
	surface->Draw_Line_Rect(bounds, p1, p2, green);
	Debug::Log("Draw_Line_Rect returned!\n");
}

void FakeTacticalClass::_Render_Layer(bool arg)
{
	this->Render_Layer(arg);

	if(Phobos::Otamaa::IsAdmin)
		this->DrawCollisionDebug();
}
DEFINE_FUNCTION_JUMP(CALL, 0x6D465F, FakeTacticalClass::_Render_Layer)

// Reversed from Is_Selectable, w/o Select call
bool FakeTacticalClass::ObjectClass_IsSelectable(ObjectClass* pThis)
{
	const auto pOwner = pThis->GetOwningHouse();
	return pOwner
		&& pOwner->ControlledByCurrentPlayer()
		&& pThis->CanBeSelected()
		&& pThis->CanBeSelectedNow();
}

void FakeTacticalClass::_Draw_Pixel_Effects(RectangleStruct* tactical_rect, RectangleStruct* effect_rect)
{
	this->Draw_Pixel_Effects(tactical_rect, effect_rect);
	this->__RenderOverlapForeignMap();
}

DEFINE_FUNCTION_JUMP(CALL, 0x6D492B, FakeTacticalClass::_Draw_Pixel_Effects)

// Bugfix, #issue 429: Retint map script disables RGB settings on light source
// Author: secsome, Starkku
void FakeTacticalClass::_Render_Objects_Near_Shroud(bool arg0, Point2D pos, RectangleStruct* a5) {
	// Update light sources if they have been flagged to be updated.
	if (ScenarioExtData::UpdateLightSources) {
		for (auto light : *LightSourceClass::Array)
		{
			if (light->Activated)
			{
				light->Activated = false;
				light->Activate();
			}
		}

		ScenarioExtData::UpdateLightSources = false;
	}

	this->Render_Objects_Near_Shroud(arg0, pos, a5);
}

DEFINE_FUNCTION_JUMP(CALL , 0x6D4471 , FakeTacticalClass::_Render_Objects_Near_Shroud)

// Fixes glitches if the map size is smaller than the screen resolution
// Author: Belonit
static constexpr float paddingTopInCell = 5;
static constexpr float paddingBottomInCell = 4.5;
#include <New/Entity/ZoomManager.h>

//TODO : zoom support if merged

static void Tactical_PositionLimits(Point2D& minimum, Point2D& maximum)
{
	const auto& mapRect = MapClass::Instance->MapRect;
	const auto& visibleRect = MapClass::Instance->VisibleRect;
	const auto& view = DSurface::ViewBounds;

	minimum.X = view->Width / 2 + (Unsorted::CellWidthInPixels / 2) * (visibleRect.X * 2 - mapRect.Width);
	maximum.X = minimum.X + Unsorted::CellWidthInPixels * visibleRect.Width - view->Width;

	minimum.Y = view->Height / 2 + (Unsorted::CellHeightInPixels / 2) * (visibleRect.Y * 2 + mapRect.Width - int(paddingTopInCell));
	maximum.Y = minimum.Y + Unsorted::CellHeightInPixels * visibleRect.Height - view->Height + int(Unsorted::CellHeightInPixels * paddingBottomInCell);
}

bool FakeTacticalClass::__ClampTacticalPos(Point2D* tacticalPos) {
	Point2D minimum;
	Point2D maximum;
	Tactical_PositionLimits(minimum, maximum);

	if (maximum.X < minimum.X)
		minimum.X = maximum.X = (minimum.X + maximum.X) / 2;

	if (maximum.Y < minimum.Y)
		minimum.Y = maximum.Y = (minimum.Y + maximum.Y) / 2;

	const auto previous = *tacticalPos;
	tacticalPos->X = std::clamp(tacticalPos->X, minimum.X, maximum.X);
	tacticalPos->Y = std::clamp(tacticalPos->Y, minimum.Y, maximum.Y);

	return tacticalPos->X != previous.X || tacticalPos->Y != previous.Y;
}

ASMJIT_PATCH(0x6D4934, Tactical_Render_OverlapForeignMap, 0x6)
{
	Point2D minimum;
	Point2D maximum;
	Tactical_PositionLimits(minimum, maximum);

	const auto& view = DSurface::ViewBounds;
	const auto& position = TacticalClass::Instance->TacticalPos;
	const int left = view->X + minimum.X - view->Width / 2 - position.X;
	const int right = view->X + maximum.X + (view->Width - view->Width / 2) - position.X;
	const int top = view->Y + minimum.Y - view->Height / 2 - position.Y;
	const int bottom = view->Y + maximum.Y + (view->Height - view->Height / 2) - position.Y;

	if (left > view->X)
	{
		RectangleStruct rect = { view->X, view->Y, left - view->X, view->Height };
		DSurface::Composite->Fill_Rect(rect, COLOR_BLACK);
	}

	if (right < view->X + view->Width)
	{
		RectangleStruct rect = { right, view->Y, view->X + view->Width - right, view->Height };
		DSurface::Composite->Fill_Rect(rect, COLOR_BLACK);
	}

	if (top > view->Y)
	{
		RectangleStruct rect = { view->X, view->Y, view->Width, top - view->Y };
		DSurface::Composite->Fill_Rect(rect, COLOR_BLACK);
	}

	if (bottom < view->Y + view->Height)
	{
		RectangleStruct rect = { view->X, bottom, view->Width, view->Y + view->Height - bottom };
		DSurface::Composite->Fill_Rect(rect, COLOR_BLACK);
	}

	return 0;
}

bool FakeTacticalClass::IsInSelectionRect(LTRBStruct* pRect, const TacticalSelectableStruct& selectable)
{
	if (selectable.Object
		&& selectable.Object->IsAlive
		&& !selectable.Object->InLimbo
		&& selectable.Object->AbstractFlags & AbstractFlags::Techno
		)
	{
		int nLocalX = selectable.Point.X - this->TacticalPos.X;
		int nLocalY = selectable.Point.Y - this->TacticalPos.Y;

		if ((nLocalX >= pRect->Left && nLocalX < pRect->Right + pRect->Left) &&
			(nLocalY >= pRect->Top && nLocalY < pRect->Bottom + pRect->Top))
		{
			return true;
		}
	}

	return false;
}

bool FakeTacticalClass::IsHighPriorityInRect(LTRBStruct* rect)
{
	for (const auto& selected : Array)
	{
		if (this->IsInSelectionRect(rect, selected) && ObjectClass_IsSelectable(selected.Object))
		{
			//auto const pExt = TechnoExtContainer::Instance.Find(static_cast<TechnoClass*>(selected.Object));
			auto const pTypeExt = GET_TECHNOTYPEEXT(((TechnoClass*)selected.Object));

			return !pTypeExt->LowSelectionPriority;
		}
	}

	return false;
}

// Reversed from Tactical::Select
void FakeTacticalClass::SelectFiltered(LTRBStruct* pRect, callback_type fpCheckCallback, bool bPriorityFiltering)
{
	Unsorted::MoveFeedback = true;

	if (pRect->Right <= 0 || pRect->Bottom <= 0 || this->SelectableCount <= 0)
		return;

	for (const auto& selected : Array) {

		if (this->IsInSelectionRect(pRect, selected)) {

			const auto pObj = selected.Object;
			auto pTechno = static_cast<TechnoClass*>(selected.Object);
			const auto pObjType = pObj->GetType();

			{
				const auto TypeExt = TechnoTypeExtContainer::Instance.Find((TechnoTypeClass*)pObjType);

				if (bPriorityFiltering){

					//auto const pExt = TechnoExtContainer::Instance.Find(pTechno);
					// Attached units shouldn't be selected regardless of the setting
					bool isLowPriorityByTechno = Phobos::Config::PrioritySelectionFiltering && TypeExt->LowSelectionPriority;

					if (isLowPriorityByTechno)
						continue;
				}

				if (Game::IsTypeSelecting())
					Game::UICommands_TypeSelect_7327D0(TypeExt->GetSelectionGroupID());
				else if (fpCheckCallback)
					(*fpCheckCallback)(pTechno);
				else {
					const auto pBldType = type_cast<BuildingTypeClass*>((TechnoTypeClass*)pObjType);
					const auto pOwner = pTechno->GetOwningHouse();

					if (pOwner
						&& pOwner->ControlledByCurrentPlayer()
						&& pTechno->CanBeSelected()
						&& (!pBldType || pBldType->IsUndeployable())
						) {
						Unsorted::MoveFeedback = !pTechno->Select();
					}
				}

			}
		}
	}

	Unsorted::MoveFeedback = true;
}

// Reversed from Tactical::MakeSelection
void FakeTacticalClass::Tactical_MakeFilteredSelection(callback_type fpCheckCallback)
{
	if (this->Band.Left || this->Band.Top)
	{
		int nLeft = this->Band.Left;
		int nRight = this->Band.Right;
		int nTop = this->Band.Top;
		int nBottom = this->Band.Bottom;

		if (nLeft > nRight)
			std::swap(nLeft, nRight);
		if (nTop > nBottom)
			std::swap(nTop, nBottom);

		LTRBStruct rect { nLeft , nTop, nRight - nLeft + 1, nBottom - nTop + 1 };

		const bool bPriorityFiltering = Phobos::Config::PrioritySelectionFiltering
			&& this->IsHighPriorityInRect(&rect);

		this->SelectFiltered(&rect, fpCheckCallback, bPriorityFiltering);

		this->Band.Left = 0;
		this->Band.Top = 0;
	}
}

template<class T, class U>
constexpr int8_t __CFADD__(T x, U y)
{
	using Wider = std::conditional_t<(sizeof(T) > sizeof(U)), T, U>;

	if constexpr (sizeof(Wider) == 1)
		return static_cast<uint8_t>(x) > static_cast<uint8_t>(x + y);
	else if constexpr (sizeof(Wider) == 2)
		return static_cast<uint16_t>(x) > static_cast<uint16_t>(x + y);
	else if constexpr (sizeof(Wider) == 4)
		return static_cast<uint32_t>(x) > static_cast<uint32_t>(x + y);
	else
		return static_cast<uint64_t>(x) > static_cast<uint64_t>(x + y);
}

/**
 *  Draw a radial to the screen.
 *
 *  @authors: CCHyper
 */

void FakeTacticalClass::__DrawRadialIndicator(
	bool draw_indicator,
	bool animate,
	Coordinate center_coord,
	ColorStruct color,
	float radius,
	bool concentric,
	bool round)
{
	if (round) {
		radius = std::round(radius);
	}

	int size;

	if (concentric) {
		size = (int)radius;
	} else {
		size = int(((double)radius + 0.5) / Math::SQRT_TWO * double(Unsorted::CellWidthInPixels)); // should be cell size global?
	}

	Point2D center_pixel = TacticalClass::Instance->CoordsToClient(center_coord);

	int halfSize = (size >= 0) ? (size / 2) : ((size - 1) / 2);

	center_pixel.X += DSurface::ViewBounds().X;
	center_pixel.Y += DSurface::ViewBounds().Y;

	RectangleStruct draw_area(
		center_pixel.X - size,
		center_pixel.Y - halfSize,
		size * 2,
		size
	);

	RectangleStruct intersect = draw_area.IntersectWith(DSurface::ViewBounds());
	if (intersect.Width <= 0 || intersect.Height <= 0) {
		return;
	}

	ColorStruct draw_color = color;

	if (animate)
	{
		draw_color.Adjust(50, ColorStruct::Empty);
	}

	unsigned ellipse_color = draw_color.ToInit();

	/**
	 *  Draw the main radial ellipse, then draw one slightly smaller to give a thicker impression.
	 */
	DSurface::Temp->Draw_Ellipse(center_pixel, size, halfSize, DSurface::ViewBounds(), ellipse_color);
	DSurface::Temp->Draw_Ellipse(center_pixel, size - 1, halfSize - 1, DSurface::ViewBounds(), ellipse_color);

	/**
	 *  Draw the sweeping indicator line.
	 */
	if (!draw_indicator) {
		return;
	}

	/**
	  *  The alpha values for the lines (producing the fall-off effect).
	**/
	static constexpr double _line_alpha[] = {
		//0.05, 0.20, 0.40, 1.0                     // original values.
		0.05, 0.10, 0.20, 0.40, 0.60, 0.80, 1.0     // new values.

	};

	constexpr double ANGLE_STEP_MULT = 0.005;
	constexpr double WWMATH_INV_TWO_PI = 0.15915494309189535;  // 1/(2*PI)
	constexpr double ANGLE_EPSILON = 0.001;                       // dbl_7E3818
	double sizeD = static_cast<double>(size);
	double halfsizeD = static_cast<double>(halfSize);

	for (size_t i = 0; i < ARRAY_SIZE(_line_alpha); ++i) {
		// Calculate animated angle based on current game frame
		int frameValue = Unsorted::CurrentFrame() + i;
		double angle = static_cast<double>(frameValue) * ANGLE_STEP_MULT;

		// Normalize angle to [0, 2*PI)
		int fullRotations = static_cast<int>(angle * WWMATH_INV_TWO_PI);
		angle -= static_cast<double>(fullRotations) * Math::GAME_TWOPI;

		// Calculate endpoint on ellipse perimeter
		int endX, endY;

		// Special case: near 90 degrees (avoid tan singularity)
		double diff90 = Math::abs(angle - Math::DEG90_AS_RAD);
		if (diff90 < ANGLE_EPSILON) {
			// Straight down (in screen coords)
			endX = center_pixel.X;
			endY = center_pixel.Y + static_cast<int>(-halfsizeD);
		}
		// Special case: near 270 degrees
		else if (Math::abs(angle - Math::THREE_PI_BY_TWO) < ANGLE_EPSILON) {
			// Straight up
			endX = center_pixel.X;
			endY = center_pixel.Y + static_cast<int>(halfsizeD);
		} else {
			// General case: calculate point on ellipse using tan
			double tanAngle = Math::tan(angle);
			double tanSq = tanAngle * tanAngle;

			// Ellipse semi-axes squared
			double aSq = halfsizeD * halfsizeD;  // Vertical (b² in standard form)
			double bSq = sizeD * sizeD;          // Horizontal (a² in standard form)

			// Point on ellipse where y = x * tan(angle)
			// Substituting into ellipse equation: x²/b² + (x*tan)²/a² = 1
			// x² * (1/b² + tan²/a²) = 1
			// x = sqrt(1 / (1/b² + tan²/a²))
			double denom = (tanSq / aSq) + (1.0 / bSq);
			double xAbs = Math::sqrt(1.0 / denom);

			// Calculate Y from ellipse equation
			// y² = a² * (1 - x²/b²)
			double yAbs = Math::sqrt((1.0 - (xAbs * xAbs) / bSq) * aSq);

			// Apply quadrant signs based on angle
			double xCoord = xAbs;
			double yCoord = yAbs;


			// Left half of ellipse (90° < angle < 270°): negate X
			if (angle > Math::DEG90_AS_RAD && angle < Math::THREE_PI_BY_TWO) {
				xCoord = -xCoord;
			}

			// Bottom half of ellipse (angle >= 180°): negate Y
			if (angle >= Math::GAME_PI) {
				yCoord = -yCoord;
			}

			endX = center_pixel.X + static_cast<int>(xCoord);
			endY = center_pixel.Y + static_cast<int>(yCoord);

		}

		// Convert to viewport-relative coordinates for line drawing
		Point2D lineStart = {
			center_pixel.X - DSurface::ViewBounds->X,
			center_pixel.Y - DSurface::ViewBounds->Y
		};

		Point2D lineEnd = {
			endX - DSurface::ViewBounds->X,
			endY - DSurface::ViewBounds->Y
		};

		float thickness = static_cast<float>(_line_alpha[i]);

		DSurface::Temp->DrawSubtractiveLine_AZB(DSurface::ViewBounds(),
										lineStart,
										lineEnd,
										draw_color,
										-500,
										-500,
										false,
										true,
										true,
										true,
										thickness);

	}
}

void FakeTacticalClass::__RenderOverlapForeignMap()
{
	auto pMapVisibleRect = &MapClass::Instance->VisibleRect;
	auto pSurfaceViewBounds = &DSurface::ViewBounds();

	{
		const int maxWidth = pSurfaceViewBounds->Width - pMapVisibleRect->Width * Unsorted::CellWidthInPixels;

		if (maxWidth > 0)
		{
			RectangleStruct rect = {
				pSurfaceViewBounds->Width - maxWidth,
				0,
				maxWidth,
				pSurfaceViewBounds->Height
			};

			DSurface::Composite->Fill_Rect(rect, COLOR_BLACK);
		}
	}

	{
		const int maxHeight = pSurfaceViewBounds->Height - (Unsorted::CellHeightInPixels * pMapVisibleRect->Height) - int(Unsorted::CellHeightInPixels * paddingBottomInCell);

		if (maxHeight > 0)
		{
			RectangleStruct rect = {
				0,
				pSurfaceViewBounds->Height - maxHeight,
				pSurfaceViewBounds->Width,
				maxHeight
			};

			DSurface::Composite->Fill_Rect(rect, COLOR_BLACK);
		}
	}
}

#include <WWKeyboardClass.h>

void DrawTransRect(BitFont* pBitInst, int* width , int index ) {

	width += 6;
	const int lineSpace = pBitInst->field_1C + 2;
	Point2D location { DSurface::ViewBounds->Width, (DSurface::ViewBounds->Height - ((index + 1) * lineSpace)) };
	RectangleStruct rect { (location.X - *width), location.Y, *width, lineSpace };

	ColorStruct fillColor { 0, 0, 0 };
	DSurface::Composite->Fill_Rect_Trans(&rect, &fillColor, (InputManagerClass::Instance->IsForceMoveKeyPressed() ? 80 : 40));
	Point2D top { rect.X - 1, rect.Y };
	Point2D bot { top.X, top.Y + lineSpace - 1 };
	DSurface::Composite->Draw_Line(top, bot, COLOR_BLACK);
}

#ifndef ___test

void __fastcall FakeTacticalClass::__DrawTimersA(int value, ColorScheme* color, int interval, const wchar_t* label, LARGE_INTEGER* _arg, bool* _arg1)
{
	BitFont* pFont = BitFont::BitFontPtr(TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background);

	const int hour = interval / 60 / 60;
	const int minute = interval / 60 % 60;
	const int second = interval % 60;
	static fmt::basic_memory_buffer<wchar_t> buffer;
	buffer.clear();
	if (hour)
	{
		fmt::format_to(std::back_inserter(buffer), L"{:02}:{:02}:{:02}", hour, minute, second);
	}
	else
	{
		fmt::format_to(std::back_inserter(buffer), L"{:02}:{:02}", minute, second);
	}
	buffer.push_back(L'\0');

	static fmt::basic_memory_buffer<wchar_t> labe_buffer;
	labe_buffer.clear();
	fmt::format_to(std::back_inserter(labe_buffer), L"{}  ", !label ? L"" : label);
	labe_buffer.push_back(L'\0');

	int width = 0;
	RectangleStruct rect_bound = DSurface::ViewBounds();
	pFont->GetTextDimension(buffer.data(), &width, nullptr, rect_bound.Width);
	ColorScheme* fore = color;

	if (!interval && _arg && _arg1)
	{
		const auto now = Game::AudioGetTime();
		if (static_cast<uint64_t>(_arg->QuadPart) < static_cast<uint64_t>(now.QuadPart)) {
			_arg->QuadPart = now.QuadPart + 1000;
			*_arg1 = !*_arg1;
		}

		if (*_arg1)
		{
			fore = ColorScheme::Array->Items[FakeRulesClass::Instance()->TimerBlinkColorScheme];
		}
	}

	int value_plusone = value + 1;
	Point2D point {
		rect_bound.Width - width - 3 ,
		rect_bound.Height - (value_plusone) * (pFont->field_1C + 2)
	};

	auto pComposite = DSurface::Composite();
	auto rect = pComposite->Get_Rect();
	Point2D _temp {};
	ColorStruct out = color->BaseColor;

	TextDrawing::Simple_Text_Print_Wide(
		&_temp,
		labe_buffer.data(),
		pComposite,
		&rect,
		&point,
		(COLORREF)out.ToInit(),
		(COLORREF)0u,
		TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background,
		true
	);

	point.X = rect_bound.Width - 3;
	point.Y = rect_bound.Height - value_plusone * (pFont->field_1C + 2);
	rect = pComposite->Get_Rect();

	TextDrawing::Simple_Text_Print_Wide(
	&_temp,
	buffer.data(),
	pComposite,
	&rect,
	&point,
	(COLORREF)out.ToInit(),
	(COLORREF)0u,
	TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background,
	true
	);
}

void __fastcall FakeTacticalClass::__DrawTimersB(int value, ColorScheme* color, int interval, const wchar_t* label, LARGE_INTEGER* _arg, bool* _arg1)
{
	BitFont* pFont = BitFont::BitFontPtr(TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background);

	const int hour = interval / 60 / 60;
	const int minute = interval / 60 % 60;
	const int second = interval % 60;
	static fmt::basic_memory_buffer<wchar_t> buffer;
	buffer.clear();
	if (hour)
	{
		fmt::format_to(std::back_inserter(buffer), L"{:02}:{:02}:{:02}", hour, minute, second);
	}
	else
	{
		fmt::format_to(std::back_inserter(buffer), L"{:02}:{:02}", minute, second);
	}
	buffer.push_back(L'\0');

	static fmt::basic_memory_buffer<wchar_t> labe_buffer;
	labe_buffer.clear();
	fmt::format_to(std::back_inserter(labe_buffer), L"{}  ", !label ? L"" : label);
	labe_buffer.push_back(L'\0');

	int width = 0;
	RectangleStruct rect_bound = DSurface::ViewBounds();
	pFont->GetTextDimension(buffer.data(), &width, nullptr, rect_bound.Width);
	ColorScheme* fore = color;

	if (!interval && _arg && _arg1)
	{
		const auto now = Game::AudioGetTime();
		if (static_cast<uint64_t>(_arg->QuadPart) < static_cast<uint64_t>(now.QuadPart)) {
			_arg->QuadPart = now.QuadPart + 1000;
			*_arg1 = !*_arg1;
		}

		if (*_arg1)
		{
			fore = ColorScheme::Array->Items[FakeRulesClass::Instance()->TimerBlinkColorScheme];
		}
	}

	int value_plusone = value + 1;
	Point2D point {
		rect_bound.Width - width - 3 ,
		rect_bound.Height - (value_plusone) * (pFont->field_1C + 2)
	};

	auto pComposite = DSurface::Composite();
	auto rect = pComposite->Get_Rect();
	Point2D _temp {};
	ColorStruct out = color->BaseColor;

	TextDrawing::Simple_Text_Print_Wide(
		&_temp,
		labe_buffer.data(),
		pComposite,
		&rect,
		&point,
		(COLORREF)out.ToInit(),
		(COLORREF)0u,
		TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background,
		true
	);

	point.X = rect_bound.Width - 3;
	point.Y = rect_bound.Height - value_plusone * (pFont->field_1C + 2);
	rect = pComposite->Get_Rect();
	out = fore->BaseColor;

	TextDrawing::Simple_Text_Print_Wide(
	&_temp,
	buffer.data(),
	pComposite,
	&rect,
	&point,
	(COLORREF)out.ToInit(),
	(COLORREF)0u,
	TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background,
	true
	);
}

void __fastcall FakeTacticalClass::__DrawTimersC(int value, ColorScheme* color, int interval, const wchar_t* label, LARGE_INTEGER* _arg, bool* _arg1)
{
	BitFont* pFont = BitFont::BitFontPtr(TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background);

	const int hour = interval / 60 / 60;
	const int minute = interval / 60 % 60;
	const int second = interval % 60;
	static fmt::basic_memory_buffer<wchar_t> buffer;
	buffer.clear();

	if (hour)
	{
		fmt::format_to(std::back_inserter(buffer), L"{:02}:{:02}:{:02}", hour, minute, second);
	}
	else
	{
		fmt::format_to(std::back_inserter(buffer), L"{:02}:{:02}", minute, second);
	}
	buffer.push_back(L'\0');

	static fmt::basic_memory_buffer<wchar_t> labe_buffer;
	labe_buffer.clear();
	fmt::format_to(std::back_inserter(labe_buffer), L"{}  ", label);
	labe_buffer.push_back(L'\0');

	int width = 0;
	RectangleStruct rect_bound = DSurface::ViewBounds();
	pFont->GetTextDimension(buffer.data(), &width, nullptr, rect_bound.Width);
	ColorScheme* fore = color;

	if (!interval && _arg && _arg1)
	{
		const auto now = Game::AudioGetTime();
		if (static_cast<uint64_t>(_arg->QuadPart) < static_cast<uint64_t>(now.QuadPart)) {
			_arg->QuadPart = now.QuadPart + 1000;
			*_arg1 = !*_arg1;
		}

		if (*_arg1)
		{
			fore = ColorScheme::Array->Items[FakeRulesClass::Instance()->TimerBlinkColorScheme];
		}
	}

	int value_plusone = value + 1;
	Point2D point {
		rect_bound.Width - width - 3 ,
		rect_bound.Height - (value_plusone) * (pFont->field_1C + 2)
	};

	auto pComposite = DSurface::Composite();
	auto rect = pComposite->Get_Rect();
	Point2D _temp {};
	ColorStruct out = color->BaseColor;

	TextDrawing::Simple_Text_Print_Wide(
		&_temp,
		labe_buffer.data(),
		pComposite,
		&rect,
		&point,
		(COLORREF)out.ToInit(),
		(COLORREF)0u,
		TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background,
		true
	);

	point.X = rect_bound.Width - 3;
	point.Y = rect_bound.Height - value_plusone * (pFont->field_1C + 2);
	rect = pComposite->Get_Rect();
	out = fore->BaseColor;

	TextDrawing::Simple_Text_Print_Wide(
	&_temp,
	buffer.data(),
	pComposite,
	&rect,
	&point,
	(COLORREF)out.ToInit(),
	(COLORREF)0u,
	TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background,
	true
	);
}

DEFINE_FUNCTION_JUMP(CALL, 0x6D49AA, FakeTacticalClass::__DrawTimersA);
DEFINE_FUNCTION_JUMP(CALL, 0x6D4B08, FakeTacticalClass::__DrawTimersB);
DEFINE_FUNCTION_JUMP(LJMP, 0x6D4B50, FakeTacticalClass::__DrawTimersC);

#else

void __fastcall FakeTacticalClass::__DrawTimers(int value, ColorScheme* color, int interval, const wchar_t* label, LARGE_INTEGER* _arg, bool* _arg1)
{
	BitFont* pFont = BitFont::BitFontPtr(TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background);

	const int hour = interval / 60 / 60;
	const int minute = interval / 60 % 60;
	const int second = interval % 60;
	fmt::basic_memory_buffer<wchar_t> buffer;

	if (hour)
	{
		fmt::format_to(std::back_inserter(buffer), L"{:02}:{:02}:{:02}", hour, minute, second);
	}
	else
	{
		fmt::format_to(std::back_inserter(buffer), L"{:02}:{:02}", minute, second);
	}

	buffer.push_back(L'\0');

	fmt::basic_memory_buffer<wchar_t> labe_buffer;
	fmt::format_to(std::back_inserter(labe_buffer), L"{}  ", label);
	labe_buffer.push_back(L'\0');

	int width = 0;
	RectangleStruct rect_bound = DSurface::ViewBounds();
	pFont->GetTextDimension(buffer.data(), &width, nullptr, rect_bound.Width);
	ColorScheme* fore = color;

	if (!interval && _arg && _arg1)
	{
		if ((unsigned __int64)_arg->QuadPart < (unsigned __int64)Game::AudioGetTime().QuadPart)
		{
			auto large = Game::AudioGetTime();
			_arg->LowPart = large.LowPart + 1000;
			_arg->HighPart = __CFADD__(large.LowPart, 1000) + large.HighPart;
			*_arg1 = !*_arg1;
		}

		if (*_arg1)
		{
			fore = ColorScheme::Array->Items[FakeRulesClass::Instance()->TimerBlinkColorScheme];
		}
	}

	int value_plusone = value + 1;
	Point2D point {
		rect_bound.Width - width - 3 ,
		rect_bound.Height - (value_plusone) * (pFont->field_1C + 2)
	};

	auto pComposite = DSurface::Composite();
	auto rect = pComposite->Get_Rect();
	Point2D _temp {};
	ColorStruct out {};
	color->BaseColor.ToColorStruct(&out);

	TextDrawing::Simple_Text_Print_Wide(
		&_temp,
		labe_buffer.data(),
		pComposite,
		&rect,
		&point,
		(COLORREF)out.ToInit(),
		(COLORREF)0u,
		TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background,
		true
	);

	point.X = rect_bound.Width - 3;
	point.Y = rect_bound.Height - value_plusone * (pFont->field_1C + 2);
	rect = pComposite->Get_Rect();
	fore->BaseColor.ToColorStruct(&out);

	TextDrawing::Simple_Text_Print_Wide(
	&_temp,
	buffer.data(),
	pComposite,
	&rect,
	&point,
	(COLORREF)out.ToInit(),
	(COLORREF)0u,
	TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background,
	true
	);
}

DEFINE_FUNCTION_JUMP(CALL, 0x6D49AA, FakeTacticalClass::__DrawTimers);
DEFINE_FUNCTION_JUMP(CALL, 0x6D4B08, FakeTacticalClass::__DrawTimers);
DEFINE_FUNCTION_JUMP(LJMP, 0x6D4B50, FakeTacticalClass::__DrawTimers);

#endif

#include <New/Entity/BannerClass.h>
#include <Ext/SWType/Body.h>
#include <Ext/Super/Body.h>

void FakeTacticalClass::__DrawTimersSW(SuperClass* pSuper, int value, int interval)
{

	BitFont* pFont = BitFont::BitFontPtr(TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background);

	auto pTypeExt = SWTypeExtContainer::Instance.Find(pSuper->Type);

	static fmt::basic_memory_buffer<wchar_t> buffer;
	buffer.clear();
	if (pTypeExt->ChargeTimer) {

		const auto percent = SWTypeExtData::GetSuperChargePercent(pSuper , pTypeExt->ChargeTimer_Backwards);

		fmt::format_to(std::back_inserter(buffer), L"{:.2f} %", percent);

	} else {
		const int hour = interval / 60 / 60;
		const int minute = interval / 60 % 60;
		const int second = interval % 60;

		if (hour) {
			fmt::format_to(std::back_inserter(buffer), L"{:02}:{:02}:{:02}", hour, minute, second);
		} else {
			fmt::format_to(std::back_inserter(buffer), L"{:02}:{:02}", minute, second);
		}
	}
    buffer.push_back(L'\0');

	static fmt::basic_memory_buffer<wchar_t> labe_buffer;
	labe_buffer.clear();
	fmt::format_to(std::back_inserter(labe_buffer), L"{}  ", !pSuper->Type->UIName ? L"" : pSuper->Type->UIName);
	labe_buffer.push_back(L'\0');

	int width = 0;
	RectangleStruct rect_bound = DSurface::ViewBounds();
	pFont->GetTextDimension(buffer.data(), &width, nullptr, rect_bound.Width);
	ColorScheme* fore = ColorScheme::Array->Items[pSuper->Owner->ColorSchemeIndex];

	if (!interval)
	{
		const auto now = Game::AudioGetTime();
		if (static_cast<uint64_t>(pSuper->BlinkTimer.QuadPart) < static_cast<uint64_t>(now.QuadPart)) {
			pSuper->BlinkTimer.QuadPart = now.QuadPart + 1000;
			pSuper->BlinkState = !pSuper->BlinkState;
		}

		if (pSuper->BlinkState)
		{
			fore = ColorScheme::Array->Items[FakeRulesClass::Instance()->TimerBlinkColorScheme];
		}
	}

	int value_plusone = value + 1;
	Point2D point {
		rect_bound.Width - width - 3 ,
		rect_bound.Height - (value_plusone) * (pFont->field_1C + 2)
	};

	auto pComposite = DSurface::Composite();
	auto rect = pComposite->Get_Rect();
	Point2D _temp {};
	ColorStruct out = ColorScheme::Array->Items[pSuper->Owner->ColorSchemeIndex]->BaseColor;

	TextDrawing::Simple_Text_Print_Wide(
		&_temp,
		labe_buffer.data(),
		pComposite,
		&rect,
		&point,
		(COLORREF)out.ToInit(),
		(COLORREF)0u,
		TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background,
		true
	);

	point.X = rect_bound.Width - 3;
	point.Y = rect_bound.Height - value_plusone * (pFont->field_1C + 2);
	rect = pComposite->Get_Rect();
	out = fore->BaseColor;

	TextDrawing::Simple_Text_Print_Wide(
	&_temp,
	buffer.data(),
	pComposite,
	&rect,
	&point,
	(COLORREF)out.ToInit(),
	(COLORREF)0u,
	TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background,
	true
	);
}

void __fastcall FakeTacticalClass::__DrawTimersD(
	int value,                          // Line number/index for positioning
	ColorScheme* color,                 // Color scheme to use
	int timeValue,                      // Time value in seconds (or digit value)
	const wchar_t* label,              // Label text to display
	TimerDisplayMode mode,              // Display mode: Percentage, Digit, or Standard
	double percentageValue,            // Percentage value (0.0 to 1.0) for percentage mode
	bool enableBlinking,               // Enable blinking animation at zero
	LARGE_INTEGER* blinkTimer,         // Timer for blink animation
	bool* blinkState                   // Current blink state
)
{
	BitFont* pFont = BitFont::BitFontPtr(TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background);

	// Format the timer text based on mode
	static fmt::basic_memory_buffer<wchar_t> buffer;
	buffer.clear();

	switch (mode)
	{
	case TimerDisplayMode::Percentage:
	{
		// Display as percentage with 2 decimal places
		fmt::format_to(std::back_inserter(buffer), L"{:.2f}%", percentageValue * 100);
		break;
	}
	case TimerDisplayMode::Digit:
	{
		// Display as plain digits
		fmt::format_to(std::back_inserter(buffer), L"{}", timeValue);
		break;
	}
	case TimerDisplayMode::Standard:
	default:
	{
		// Display as MM:SS or HH:MM:SS
		const int hour = timeValue / 60 / 60;
		const int minute = timeValue / 60 % 60;
		const int second = timeValue % 60;

		if (hour)
		{
			fmt::format_to(std::back_inserter(buffer), L"{:02}:{:02}:{:02}", hour, minute, second);
		}
		else
		{
			fmt::format_to(std::back_inserter(buffer), L"{:02}:{:02}", minute, second);
		}
		break;
	}
	}
	buffer.push_back(L'\0');

	// Prepare label buffer
	static fmt::basic_memory_buffer<wchar_t> label_buffer;
	label_buffer.clear();
	fmt::format_to(std::back_inserter(label_buffer), L"{}  ", !label ? L"" : label);
	label_buffer.push_back(L'\0');

	// Get text dimensions
	int width = 0;
	RectangleStruct rect_bound = DSurface::ViewBounds();
	pFont->GetTextDimension(buffer.data(), &width, nullptr, rect_bound.Width);

	ColorScheme* fore = color;

	// Handle blinking for zero time (only for standard mode)
	if (enableBlinking && mode == TimerDisplayMode::Standard && timeValue == 0 && blinkTimer && blinkState)
	{
		const auto now = Game::AudioGetTime();
		if (static_cast<uint64_t>(blinkTimer->QuadPart) < static_cast<uint64_t>(now.QuadPart))
		{
			blinkTimer->QuadPart = now.QuadPart + 1000;
			*blinkState = !*blinkState;
		}

		if (*blinkState)
		{
			fore = ColorScheme::Array->Items[FakeRulesClass::Instance()->TimerBlinkColorScheme];
		}
	}

	// Calculate position
	int value_plusone = value + 1;
	int yOffset = value_plusone * (pFont->field_1C + 2);
	Point2D point {
		rect_bound.Width - width - 3,
		rect_bound.Height - yOffset
	};

	auto pComposite = DSurface::Composite();
	auto rect = pComposite->Get_Rect();
	Point2D _temp {};
	ColorStruct out = color->BaseColor;

	// Draw label with position adjustment for percentage mode
	if (mode == TimerDisplayMode::Percentage)
	{
		Point2D labelPoint = point;
		labelPoint.X += 8;
		TextDrawing::Simple_Text_Print_Wide(
			&_temp,
			label_buffer.data(),
			pComposite,
			&rect,
			&labelPoint,
			(COLORREF)out.ToInit(),
			(COLORREF)0u,
			TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background,
			true
		);
	}
	else
	{
		TextDrawing::Simple_Text_Print_Wide(
			&_temp,
			label_buffer.data(),
			pComposite,
			&rect,
			&point,
			(COLORREF)out.ToInit(),
			(COLORREF)0u,
			TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background,
			true
		);
	}

	// Draw timer text with position adjustment for digit mode
	point.X = rect_bound.Width - 3;
	if (mode == TimerDisplayMode::Digit)
	{
		point.X -= 2;
	}

	point.Y = rect_bound.Height - yOffset;
	rect = pComposite->Get_Rect();

	TextDrawing::Simple_Text_Print_Wide(
		&_temp,
		buffer.data(),
		pComposite,
		&rect,
		&point,
		(COLORREF)out.ToInit(),
		(COLORREF)0u,
		TextPrintType::UseGradPal | TextPrintType::Right | TextPrintType::NoShadow | TextPrintType::Metal12 | TextPrintType::Background,
		true
	);
}

void FakeTacticalClass::DrawMissionTimer(int lineIndex, ColorScheme* colorScheme)
{
	const auto& timer = ScenarioClass::Instance->MissionTimer;
	const int timerPassed = (timer.CurrentTime - timer.StartTime) / 15;
	const int timeLeft = (timer.CurrentTime - timer.StartTime) / 15;

	static LARGE_INTEGER blinkTimer = {};
	static bool blinkState = false;

	// Get the timer type from ScenarioExt
	TimerDisplayMode timerType = (TimerDisplayMode)ScenarioExtData::Instance()->MissionTimer_Type;
	bool isReverse = ScenarioExtData::Instance()->MissionTimer_Reverse;

	switch (timerType)
	{
	case TimerDisplayMode::Percentage: // Case 1
	{
		int totalTime = timerPassed + timeLeft;
		double percentage = 0.0;

		if (totalTime > 0)
		{
			if (isReverse)
				percentage = static_cast<double>(timeLeft) / totalTime;
			else
				percentage = static_cast<double>(totalTime - timeLeft) / totalTime;
		}
		else
		{
			percentage = 1.0;
		}

		FakeTacticalClass::__DrawTimersD(
			lineIndex,                      // Line position
			colorScheme,                    // Color scheme
			0,                              // timeValue (not used for percentage)
			L"Mission",                     // Label text
			TimerDisplayMode::Percentage,   // Display mode
			percentage,                     // Percentage value (0.0 to 1.0)
			false,                          // Enable blinking (disabled for percentage)
			&blinkTimer,                    // Blink timer
			&blinkState                     // Blink state
		);
		break;
	}
	case TimerDisplayMode::Digit: // Case 2
	{
		int displayTime = isReverse ? timerPassed : timeLeft;

		FakeTacticalClass::__DrawTimersD(
			lineIndex,
			colorScheme,
			displayTime,                    // Display raw value
			L"Timer",                       // Label
			TimerDisplayMode::Digit,        // Digit mode
			0.0,                            // Percentage not used
			false,                          // No blinking for digit mode
			&blinkTimer,
			&blinkState
		);
		break;
	}
	case TimerDisplayMode::LocalVariable: // Variable from variables[0]
	{
		int timeValue = 0;
		const auto& variables = ScenarioExtData::Instance()->GetVariables(false);
		if (const auto& it = variables->tryfind(ScenarioExtData::Instance()->MissionTimer_Variable))
			timeValue = it->Value;

		FakeTacticalClass::__DrawTimersD(
			lineIndex,
			colorScheme,
			timeValue,                      // Value from variable
			L"Var Timer",                   // Label
			TimerDisplayMode::Digit,        // Show as digit
			0.0,
			true,                           // Enable blinking for variable timer
			&blinkTimer,
			&blinkState
		);
		break;
	}
	case TimerDisplayMode::GlobalVariable: // Variable from variables[1]
	{
		int timeValue = 0;

		const auto& variables = ScenarioExtData::Instance()->GetVariables(true);
		if (const auto& it = variables->tryfind(ScenarioExtData::Instance()->MissionTimer_Variable))
			timeValue = it->Value;

		FakeTacticalClass::__DrawTimersD(
			lineIndex,
			colorScheme,
			timeValue,                      // Value from variable
			L"Var Timer",                   // Label
			TimerDisplayMode::Digit,        // Show as digit
			0.0,
			true,                           // Enable blinking for variable timer
			&blinkTimer,
			&blinkState
		);
		break;
	}
	default: // Case 0 or others - Standard mode
	{
		int displayTime = isReverse ? timerPassed : timeLeft;

		FakeTacticalClass::__DrawTimersD(
			lineIndex,
			colorScheme,
			displayTime,                    // Time in seconds
			L"Time",                        // Label
			TimerDisplayMode::Standard,     // Standard MM:SS format
			0.0,                            // Percentage not used
			true,                           // Enable blinking at zero
			&blinkTimer,                    // Blink timer
			&blinkState                     // Blink state
		);
		break;
	}
	}
}

bool __fastcall FakeTacticalClass::TypeSelectFilter(TechnoClass* pTechno, DynamicVectorClass<const char*>& names)
{
	const auto pTechnoType = GET_TECHNOTYPE(pTechno);
	const auto pTypeExt = TechnoTypeExtContainer::Instance.Find(pTechnoType);
	const char* id = pTypeExt->GetSelectionGroupID(pTechnoType);

	if (std::ranges::none_of(names, [id](const char* pID) { return IS_SAME_STR_(pID, id); }))
		return false;

	if (pTechnoType->Gunner && !TacticalExtData::IFVGroups.empty()) {
		const std::string gunnerID = pTypeExt->GetGunnerID(pTechno->CurrentWeaponNumber);

		if (std::ranges::none_of(TacticalExtData::IFVGroups, [gunnerID](const std::string& id) {
			return !_stricmp(id.c_str(), gunnerID.c_str()); 
			})) return false;
	}

	if (pTechno->CanBeSelectedNow() || ((pTechno->WhatAmI() == BuildingClass::AbsID && (pTechnoType->UndeploysInto || FakeRulesClass::Instance()->BuildingTypeSelectable))))
		return true;

	return false;
}

IStream* TacticalExtData::g_pStm = nullptr;
std::unique_ptr<TacticalExtData> TacticalExtData::Data = nullptr;
std::vector<std::string> TacticalExtData::IFVGroups;

void TacticalExtData::Allocate(TacticalClass* pThis)
{
	Data = std::make_unique<TacticalExtData>();
	Data->AttachedToObject = pThis;
}

void TacticalExtData::Remove(TacticalClass* pThis)
{
	Data = nullptr;
}

void TacticalExtData::Screen_Flash_AI()
{
	static bool _is_fading_in = false;
	static bool _is_fading_out = false;
	static MSTimerClass _fading_in_timer;
	static MSTimerClass _fading_out_timer;
	static constexpr int FADE_IN_RATE = 1000 / 4;
	static constexpr int FADE_OUT_RATE = 1000 / 3;

	/**
	 *  If a screen flash was triggered, initialize the timers.
	 */

	if (IsPendingScreenFlash)
	{
		_is_fading_in = true;
		_is_fading_out = false;
		_fading_in_timer = FADE_IN_RATE;
		IsPendingScreenFlash = false;

	}

	/**
	 *  Fading from white to game.
	 */

	if (_is_fading_out)
	{
		if (_fading_out_timer.Expired())
		{
			_is_fading_out = false;
		}

		unsigned adjust = (_fading_out_timer.GetTimeLeft())*ScreenFlashTrans / FADE_OUT_RATE;
		DSurface::Composite->Fill_Rect_Trans(&TacticalClass::view_bound(), &ScreenFlashColor, adjust);
	}

	/**
	 *  Fading from game to white.
	 */

	if (_is_fading_in)
	{
		if (_fading_in_timer.Expired())
		{
			_is_fading_in = false;
		}

		unsigned adjust = (FADE_IN_RATE - _fading_in_timer.GetTimeLeft()) * ScreenFlashTrans / FADE_IN_RATE;
		DSurface::Composite->Fill_Rect_Trans(&TacticalClass::view_bound(), &ScreenFlashColor, adjust);

		/**
		 *  Flag and prepare the fade back timer.
		 */

		if (!_is_fading_in)
		{
			_is_fading_out = true;
			_fading_out_timer = FADE_OUT_RATE;
		}
	}
}

//#pragma optimize("", off )
void FakeTacticalClass::_Render(DSurface* pSurface, bool flag, TacticalRenderMode eMode)
{
	// =========================================================
   // 1.  Init + scroll delta
   // =========================================================
	this->SelectableCount = 0;

	const bool boundsChanged = this->checkbuildingbounds_6D9B50(DSurface::ViewBounds());

	int deltaX = this->LastTacticalPos.X - this->TacticalPos.X;
	int deltaY = this->LastTacticalPos.Y - this->TacticalPos.Y;

	// =========================================================
	// 2a.  Dirty flag / force-full-redraw
	// =========================================================
	if (eMode != TacticalRenderMode::All0)
	{
		if (tacticaldrawflag_B0E63C())
			flag = true;
	}
	else
	{
		if ((int)Math::abs(deltaX) < DSurface::ViewBounds->Width &&
			(int)Math::abs(deltaY) < DSurface::ViewBounds->Height)
		{
			tacticaldrawflag_B0E63C = 0;
		}
		else
		{
			flag = true;
			tacticaldrawflag_B0E63C = 1;
		}
	}

	if (flag) { deltaX = 0; deltaY = 0; }

	// =========================================================
	// 2b.  Decide whether a full tile redraw is needed
	// =========================================================
	const auto posChanged = [&]() -> bool
		{
			return this->Redrawing
				|| (Drawing::DirtyAreas->Count > 0)
				|| (this->TacticalPos.X != this->LastTacticalPos.X)
				|| (this->TacticalPos.Y != this->LastTacticalPos.Y);
		};

	bool doTileDraw;
	if (eMode == TacticalRenderMode::Moving_Animating)
	{
		doTileDraw = false;
	}
	else if (flag)
	{
		doTileDraw = true;
	}
	else if (this->field_D7C)
	{
		doTileDraw = boundsChanged || posChanged();
	}
	else if (boundsChanged || this->Redrawing)
	{
		doTileDraw = true;
	}
	else if (Drawing::DirtyAreas->Count > 0
		 || this->TacticalCoord.X != this->LastTacticalCoord.X
		 || this->TacticalCoord.Y != this->LastTacticalCoord.Y)
	{
		doTileDraw = posChanged();
	}
	else
	{
		doTileDraw = false;
	}

	if (doTileDraw)
	{
		// =====================================================
		// 3.  Scroll blit / full-clear
		// =====================================================
		const int absDX = (int)Math::abs(deltaX);
		const int absDY = (int)Math::abs(deltaY);

		if (deltaX || deltaY)
		{
			RectangleStruct srcR = {
				TacticalClass::view_bound->X + (deltaX < 0 ? -deltaX : 0),
				TacticalClass::view_bound->Y + (deltaY < 0 ? -deltaY : 0),
				TacticalClass::view_bound->Width - absDX,
				TacticalClass::view_bound->Height - absDY
			};
			RectangleStruct dstR = {
				TacticalClass::view_bound->X + (deltaX > 0 ? deltaX : 0),
				TacticalClass::view_bound->Y + (deltaY > 0 ? deltaY : 0),
				TacticalClass::view_bound->Width - absDX,
				TacticalClass::view_bound->Height - absDY
			};

			if (eMode == TacticalRenderMode::All0 || eMode == TacticalRenderMode::All3)
			{
				DSurface::Composite->Copy_From_WithRect(dstR,
					DSurface::Tile(), srcR, 0, 1);
				ZBuffer::Instance->BlitAt(-deltaX, -deltaY, 0xFFFF);
				ABuffer::Instance->BlitAt(-deltaX, -deltaY, 127);

				//std::swap(DSurface::Composite(), DSurface::Tile());
				auto wasTile = DSurface::Tile();
				auto wasComposite = DSurface::Composite();
				DSurface::Tile = wasComposite;
				DSurface::Composite = wasTile;
				pSurface = DSurface::Composite();
				DSurface::Temp = DSurface::Composite();
			}

		}
		else if (flag
			 && (eMode == TacticalRenderMode::All0 || eMode == TacticalRenderMode::All3))
		{
			ZBuffer::Instance->Fill(0xFFFF);
			ABuffer::Instance->Fill(127);
		}

		if (eMode == TacticalRenderMode::All0)
			return;

		// =====================================================
		// 4.  Ground-layer building rendering
		// =====================================================
		if (!Unsorted::MAP_DEBUG_MODE())
		{
			RectangleStruct Ground_Layer_(DSurface::ViewBounds->X - 64, DSurface::ViewBounds->Y - 64,
				DSurface::ViewBounds->Width + 128, DSurface::ViewBounds->Height + 128);

			this->Render_Buildings_In_Ground_Layer_0(Ground_Layer_);
		}

		// =====================================================
		// 5.  Lock DSurface::Instance + terrain rendering
		// =====================================================
		DSurface* const prevDSurface_Temp = DSurface::Temp();
		DSurface::Temp = DSurface::Tile();
		DSurface::Tile->Lock(0, 0);

		if (eMode == TacticalRenderMode::Terrain || eMode == TacticalRenderMode::All3)
		{
			const bool scrollR = this->LastTacticalPos.X > this->TacticalPos.X;
			const bool scrollL = this->LastTacticalPos.X < this->TacticalPos.X;
			const bool scrollD = this->LastTacticalPos.Y > this->TacticalPos.Y;
			const bool scrollU = this->LastTacticalPos.Y < this->TacticalPos.Y;

			RectangleStruct xStripL = { DSurface::ViewBounds->X,
							 DSurface::ViewBounds->Y,
							 absDX, DSurface::ViewBounds->Height };
			RectangleStruct xStripR = { DSurface::ViewBounds->X + DSurface::ViewBounds->Width - absDX,
							 DSurface::ViewBounds->Y,
							 absDX, DSurface::ViewBounds->Height };

			RectangleStruct xClipL = RectangleStruct::Intersect(xStripL, DSurface::ViewBounds(), 0, 0);
			RectangleStruct xClipR = RectangleStruct::Intersect(xStripR, DSurface::ViewBounds(), 0, 0);

			const int yX = scrollR
				? (DSurface::ViewBounds->X + absDX)
				: DSurface::ViewBounds->X;
			const int yW = (scrollR || scrollL)
				? (DSurface::ViewBounds->Width - absDX)
				: DSurface::ViewBounds->Width;

			RectangleStruct yStripT = { yX, DSurface::ViewBounds->Y,
							 yW, absDY };
			RectangleStruct yStripB = { yX, DSurface::ViewBounds->Y + DSurface::ViewBounds->Height - absDY,
							 yW, absDY };

			RectangleStruct yClipT = RectangleStruct::Intersect(yStripT, DSurface::ViewBounds(), 0, 0);
			RectangleStruct yClipB = RectangleStruct::Intersect(yStripB, DSurface::ViewBounds(), 0, 0);

			RectangleStruct maintained = {
				DSurface::ViewBounds->X + (scrollR ? absDX : 0),
				DSurface::ViewBounds->Y + (scrollD ? absDY : 0),
				DSurface::ViewBounds->Width - absDX,
				DSurface::ViewBounds->Height - absDY
			};

			RectangleStruct xDirty = {}, yDirty = {};
			if (scrollR) xDirty = xClipL;
			else if (scrollL) xDirty = xClipR;
			if (scrollD) yDirty = yClipT;
			else if (scrollU) yDirty = yClipB;

			this->Render_Objects_Near_Shroud(flag, Point2D(deltaX, deltaY), &maintained);
			this->Render_Shroud(&xDirty, &yDirty, &maintained, flag);
			this->Render_Tiles(&xDirty, &yDirty, flag);
			this->Render_Fog(&xDirty, &yDirty, flag);
			this->Render_Overlays(&xDirty, &yDirty, flag);
			this->Render_Terrain_Objects(&xDirty, &yDirty, flag);
			this->Render_Cell_Shadows(&xDirty, &yDirty, flag);
			this->Render_Buildings(&xDirty, &yDirty, flag);

			Drawing::DirtyAreas->reset(0);

			DSurface::Temp->Unlock();
			DSurface::Temp = prevDSurface_Temp;
			this->VisibleCellCount = 0;
		}
	} // end doTileDraw

	// =========================================================
	// 6.  Sync last-known positions
	// =========================================================
	this->LastTacticalPos.X = this->TacticalPos.X;
	this->LastTacticalPos.Y = this->TacticalPos.Y;
	this->LastTacticalCoord.X = this->TacticalCoord.X;
	this->LastTacticalCoord.Y = this->TacticalCoord.Y;

	// =========================================================
	// 7.  Mode-based surface copy + early exits
	// =========================================================
	if (eMode == TacticalRenderMode::Terrain || eMode == TacticalRenderMode::All3)
	{
		DSurface::Temp->Copy_From_WithRect(DSurface::ViewBounds(),
		DSurface::Tile(), DSurface::ViewBounds(), 0, 1);
	}

	if (eMode == TacticalRenderMode::Terrain)
		return;

	if (eMode != TacticalRenderMode::Moving_Animating && eMode != TacticalRenderMode::All3)
		return;

	// =========================================================
	// 8.  Animation / overlay rendering
	// =========================================================
	this->Fill_Building_Selectables(DSurface::ViewBounds());

	pSurface->Lock(0, 0);

	DSurface* const prevAnimSurface = DSurface::Temp();
	DSurface::Temp = pSurface;

	// --- First pass ---
	this->Draw_Waypoint_Stuff(false);
	this->Draw_Rally_Points(false);
	this->draw_placement(false);

	// [H1] @0x6D4656  IonBlastDrawAll
	VeinholeMonsterClass::DrawAll();
	IonBlastClass::DrawAll();

	this->Render_Layers(true);
	SpotlightClass::Draw_All();

	// [H2] @0x6D4669  LaserDrawclassDrawAll
	LaserDrawClass::DrawAll();
	EBolt::DrawAll();
	TacticalExtData::Instance()->Screen_Flash_AI();

	// SUSPECT: original DEFINE_FUNCTION_JUMP(CALL, 0x6D4669, ...) only retargets the call at
	//ElectricBoltManager::Draw_All(); //self coded EBolt attempt to replace the original(disabled)

	LineTrail::Draw_All();
	RadBeam::Draw_All();

	this->Draw_super_lines_circles();

	FlyingStrings::Instance.UpdateAll();
	MapChoiceBoxClass::DrawWaypoint();
	MapTextBoxClass::DrawAll();

	BeaconManagerClass::Instance->Draw(
		DSurface::Temp(),
		DSurface::ViewBounds());

	this->Draw_Band_Box();

	// --- Second pass ---
	this->Draw_Waypoint_Stuff(true);
	this->Draw_Rally_Points(true);
	this->draw_placement(true);

	const bool inPlanningMode = PlanningNodeClass::PlanningModeActive();
	if (inPlanningMode) {
		PlanningNodeClass::plannodes_63B0A0();
		PlanningNodeClass::plannodes_63B150();
	}

	// =========================================================
	// 8a.  Per-techno overlays
	// =========================================================
	for (auto pTech : *TechnoClass::Array) {
		if (!pTech)
			continue;

		//check are modified to allow pre-check for  dead techno pt1
		const bool isAlive = pTech->Health > 0 && pTech->IsAlive;

		//check are modified to allow pre-check for  dead techno pt2
		if (!isAlive 
			|| pTech->IsCrashing 
			|| pTech->IsSinking
			|| (pTech->WhatAmI() == UnitClass::AbsID && ((UnitClass*)pTech)->DeathFrameCounter > 0)
			)
			continue;

		if (pTech->WhatAmI() == BuildingClass::AbsID) {
			if (BuildingExtContainer::Instance.Find(static_cast<BuildingClass*>(pTech))->LimboID >= 0) {
				continue;
			}
		}

		const bool controlled = pTech->Owner->ControlledByCurrentPlayer();

		if (!controlled)
		{
			if (pTech->AbstractFlags & AbstractFlags::Foot
				&& !pTech->InLimbo)
			{
				//check are modified to allow more condition that allow techno to be sensed
				//like ability or AE
				auto pExt = TechnoExtContainer::Instance.Find(pTech);
				if (pTech->LocomotorSource && !pExt->AE.flags.Has(AEFlag::Untrackable) && !TechnoExtData::IsUntrackable(pTech) && pTech->CurrentlyOnSensor())
					((FootClass*)pTech)->draw_dashed_4DC340();
			}

			if (inPlanningMode) continue;

		}
		else
		{
			if (inPlanningMode) continue;
			if (pTech->IsSelected && Unsorted::ActionLinesEnabled())
				pTech->DrawActionLines(false, false);
		}

		// --- Shared block: extra links + capture/airstrike (runs for all when !planning) ---

		{
			// [H3] @0x6D47A6  TacticalClass_Render_Techno
			// Slave / Spawn / Team-leader indicator lines.
			// Lambda lets an "abort extras" path short-circuit without skipping vanilla CM below.
			if (!pTech->InLimbo)
			{
				auto drawExtraLinks = [&]() -> void
					{
						// Slave owner
						if (auto const pSlaveOwner = pTech->SlaveOwner)
						{
							if (!pSlaveOwner->IsSelected) return;
							Drawing::DrawLinesTo(
								pSlaveOwner->GetRenderCoords(),
								pTech->Location,
								pSlaveOwner->Owner->Color);
						}

						// Spawn owner (admin only)
						if (Phobos::Otamaa::IsAdmin)
						{
							if (auto const pSpawnOwner = pTech->SpawnOwner)
							{
								if (!pSpawnOwner->IsSelected) return;
								Drawing::DrawLinesTo(
									pSpawnOwner->GetRenderCoords(),
									pTech->Location,
									pSpawnOwner->Owner->Color);
							}
						}

						// Team leader
						if (ShowTeamLeaderCommandClass::IsActivated())
						{
							auto const pFoot = flag_cast_to<FootClass*, false>(pTech);
							if (!pFoot) return;
							if (!pFoot->BelongsToATeam()) return;
							if (auto pTeam = pFoot->Team)
							{
								if (auto const pLeader = pTeam->FetchLeader())
								{
									if (pLeader != pFoot)
									{
										Drawing::DrawLinesTo(
											pLeader->GetRenderCoords(),
											pTech->Location,
											pLeader->Owner->Color);
									}
								}
							}
						}
					};
				drawExtraLinks();
			}

			// Vanilla: own capture-manager link
			if (FakeCaptureManagerClass* cm = (FakeCaptureManagerClass*)pTech->CaptureManager) {
				if (cm->__Should_Draw_Link())
					cm->__DrawControlLinks();
			}

			{
				if (TechnoClass* orig = pTech->MindControlledBy) {
					if (FakeCaptureManagerClass* cm = (FakeCaptureManagerClass*)orig->CaptureManager) {
						if (cm->__Should_Draw_Link())
							cm->__DrawControlLinks();
					}
				}
			}
		}

		// Airstrike target wobble indicator
		if (AirstrikeClass* pStrike = pTech->Airstrike)
		{
			if (pStrike->Owner == pTech)
			{
				if (ObjectClass* pTarget = pStrike->Target)
				{
					//check here modified to allow other techno to be drawn red as it targeted
					// by the Airstrike (phobos)
					//if (pTarget->r.m.o.a.vftable->t.r.m.o.a.Kind_Of(&pTarget->r.m.o.a) == RTTI_BUILDING)
					{

						const double t = (double)(int)(timeGetTime() >> 7);

						CoordStruct pCenter = pTarget->GetCoords();

						const int targX = pCenter.X;
						const int targY = pCenter.Y;
						const int targZ = pCenter.Z;

						CoordStruct wobble = {
							(int)(Math::cos(t * 0.37) * 15.0 + targX),
							targY,
							(int)(Math::sin(t) * 15.0 + targZ)
						};

						// SUSPECT @0x6D48F6: IDA shows v34=v44 (loop index clobber);
						// likely a register-reload misread since asm restores i from stack.
						//FakeTechnoClass* pFakeTech = (FakeTechnoClass*)pTech;
						CoordStruct flh = pTech->GetFLH(0, 0,0,0);

						FakeTechnoClass::__Draw_Airstrike_Flare(
							pTech,
							discard_t(),
							flh,
							wobble);
					}
				}
			}
		}
	} // end techno loop

	if (inPlanningMode)
		PlanningNodeClass::draw_63B2F0();

	auto viewBounds = DSurface::ViewBounds();
	this->Draw_Pixel_Effects(&viewBounds, &viewBounds);

	DSurface::Temp = prevAnimSurface;
	pSurface->Unlock();

	// =========================================================
	// 9.  HUD timer displays
	// =========================================================
	int timerSlot = 0;

	// --- Mission countdown ---
	if (ScenarioClass::Instance->MissionTimer.StartTime != -1) {
		this->DrawMissionTimer(timerSlot++, ColorScheme::Array->Items[HouseClass::CurrentPlayer->ColorSchemeIndex]);
	}

	// --- Superweapon timers ---
	// [H4] @0x6D49C9  TacticalClass_Render_SWText_Hide — skip whole loop when hidden.
	if (ToggleSuperTimersCommandClass::ShowSuperWeaponTimers)
	{
		const int superCount = SuperClass::ShowTimers->Count;
		for (int si = 0; si < superCount; ++si)
		{
			SuperClass* const pSuper = (SuperClass*)SuperClass::ShowTimers->Items[si];
			int rem = pSuper->RechargeTimer.GetTimeLeft();

			// Single-player suspended super: only display if not at full charge
			if (pSuper->IsOnHold && SessionClass::Instance->GameMode == GameMode::Campaign) {
				if (rem == pSuper->GetRechargeTime())
					continue;
			}

			// [H5] @0x6D4A35  TacticalClass_Render_SWText
			// Replaces vanilla Print_Timer_On_Tactical(slot, scheme, secs, uiName, &text_48, &blink)
			// with the Phobos widget. `interval` is in seconds (rem / 15).
			this->__DrawTimersSW(pSuper, timerSlot++, rem / 15);
		}
	}

	static bool _RadarblackoutTimerLoaded = false;
	static const wchar_t* _Radartext_ = nullptr;
	if(!_RadarblackoutTimerLoaded){
		_Radartext_ = GeneralUtils::LoadStringUnlessMissing("MSG:RadarBlackoutTimer",L"RadarOff-Line");
		_RadarblackoutTimerLoaded = true;
	}

	static bool _blackoutTimerLoaded = false;
	static const wchar_t* _text_ = nullptr;
	if(!_blackoutTimerLoaded){
		_text_ = GeneralUtils::LoadStringUnlessMissing("MSG:BlackoutTimer",L"PowerOff-Line");
		_blackoutTimerLoaded = true;
	}

	// --- Force-shield blackout timers (one per house) ---
	for(auto pH : *HouseClass::Array) {
		int rem = pH->RadarBlackoutTimer.GetTimeLeft();
		if (rem > 0) {
			this->__DrawTimersA(
				timerSlot++,
				ColorScheme::Array->Items[pH->ColorSchemeIndex],
				rem / 15,
				_Radartext_, 0, 0);
		}

		int pWrrem = pH->PowerBlackoutTimer.GetTimeLeft();

		if (pWrrem > 0) {
			this->__DrawTimersA(
				timerSlot++,
				ColorScheme::Array->Items[pH->ColorSchemeIndex],
				pWrrem / 15,
				_text_, 0, 0);
		}
	}

	MapChoiceBoxClass::DrawScreen();
	this->__DrawAllTacticalText(this->ScreenText);
	this->field_D7C = 0;
	this->Redrawing = 0;
}
//#pragma optimize("", on )
// =============================
// container hooks

ASMJIT_PATCH(0x6D1E24, TacticalClass_CTOR, 0x5)
{
	GET(TacticalClass*, pItem, ESI);

	TacticalExtData::Allocate(pItem);

	return 0;
}

ASMJIT_PATCH(0x6DC48E, TacticalClass_DTOR_A, 0xA)
{
	GET(TacticalClass*, pItem, ESI);
	TacticalExtData::Remove(pItem);
	return 0;
}

ASMJIT_PATCH(0x6D1E9B, TacticalClass_DTOR_B, 0xA)
{
	GET(TacticalClass*, pItem, ECX);
	TacticalExtData::Remove(pItem);
	return 0;
}

ASMJIT_PATCH(0x6DBE00, TacticalClass_SaveLoad_Prefix, 0x8)
{
	GET_STACK(IStream*, pStm, 0x8);

	TacticalExtData::g_pStm = pStm;

	return 0;
}ASMJIT_PATCH_AGAIN(0x6DBD20, TacticalClass_SaveLoad_Prefix, 0x7)

ASMJIT_PATCH(0x6DBDED, TacticalClass_Load_Suffix, 0x6)
{
	auto buffer = TacticalExtData::Instance();
	if (!buffer)
		Debug::FatalErrorAndExit("TacticalClassExt_Load Apparently TacticalExtData Global Pointer is missing !/n ");

	PhobosByteStream Stm(0);
	if (Stm.ReadFromStream(TacticalExtData::g_pStm))
	{
		PhobosStreamReader Reader(Stm);

		if (Reader.Expect(TacticalExtData::Canary) && Reader.RegisterChange(buffer))
			buffer->LoadFromStream(Reader);
	}

	return 0;
}

ASMJIT_PATCH(0x6DBE18, TacticalClass_Save_Suffix, 0x5)
{
	auto buffer = TacticalExtData::Instance();

	if (!buffer)
		Debug::FatalErrorAndExit("TacticalClassExt_Save Apparently TacticalExtData Global Pointer is missing !/n ");

	PhobosByteStream saver(sizeof(TacticalExtData));
	PhobosStreamWriter writer(saver);

	writer.Save(TacticalExtData::Canary);
	writer.Save(buffer);

	buffer->SaveToStream(writer);
	saver.WriteToStream(TacticalExtData::g_pStm);

	return 0;
}

#pragma region Perf_FixFor_GetOcclusion
namespace
{
	// Shroud shape frame for each combination of uncovered neighbours (0x7F4194).
	const signed char* const ShadowFrames = reinterpret_cast<const signed char*>(0x7F4194);

	struct Neighbour
	{
		short X, Y;
		int Bit;
	};

	// In the original's lookup order.
	constexpr Neighbour Neighbours[] = {
		{ -1, -1, 0x40 }, { 0, -1, 0x80 }, { 1, -1, 0x01 },
		{ -1, 0, 0x20 }, { 1, 0, 0x02 },
		{ -1, 1, 0x10 }, { 0, 1, 0x08 }, { 1, 1, 0x04 },
	};

	template <typename Flags>
	__forceinline int ShadowOf(const volatile CellStruct& cell, Flags CellClass::* field,
		std::type_identity_t<Flags> covered, std::type_identity_t<Flags> seen)
	{
		const Flags centre = MapClass::Instance->GetCellAt(CellStruct { cell.X, cell.Y })->*field;
		if (!(centre & seen))
			return (centre & covered) ? -1 : -2;

		int index = 0;
		for (auto const& neighbour : Neighbours)
		{
			const CellStruct at { static_cast<short>(cell.X + neighbour.X), static_cast<short>(cell.Y + neighbour.Y) };
			if (!(MapClass::Instance->GetCellAt(at)->*field & seen))
				index |= neighbour.Bit;
		}

		return ShadowFrames[index];
	}
}

int FakeTacticalClass::_GetOcclusion(const CellStruct& cell, bool useAlt) const
{
	const volatile CellStruct& current = cell;
	if (!useAlt)
		return ShadowOf(current, &CellClass::AltFlags, AltCellFlags::Clear, AltCellFlags::Mapped);

	return ShadowOf(current, &CellClass::Flags, CellFlags::CenterRevealed | CellFlags::EdgeRevealed, CellFlags::EdgeRevealed);
}

DEFINE_FUNCTION_JUMP(LJMP, 0x6D8700, FakeTacticalClass::_GetOcclusion);
#pragma endif