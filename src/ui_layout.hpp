#pragma once

#include "common.hpp"

struct UIRect
{
    glm::vec2 position;
    glm::vec2 size;

    // Check hover or click
    bool contains(glm::vec2 point) const
    {
        return point.x >= position.x &&
               point.x < position.x + size.x &&
               point.y >= position.y &&
               point.y < position.y + size.y;
    }
};

inline UIRect getMenuButtonRect()
{
    const float width = 150.f;
    const float height = 60.f;
    const float margin = 20.f;

    return UIRect{
        glm::vec2(window_width_px - width - margin, margin),
        glm::vec2(width, height)};
}

inline constexpr float MENU_SCALE = 2.f / 3.f;

inline UIRect getMenuPanelRect()
{
    const glm::vec2 panel_size = glm::vec2(620.f, 540.f) * MENU_SCALE;

    const glm::vec2 screen_size(
        static_cast<float>(window_width_px),
        static_cast<float>(window_height_px));

    return UIRect{(screen_size - panel_size) * 0.5f, panel_size};
}

inline UIRect getMenuItemRect(int index)
{
    /*  0 → Resume
        1 → Manual
        2 → Load Game
        3 → Save
        4 → Save & Return to Home    */
    if (index < 0 || index >= 5)
    {
        return UIRect{glm::vec2(0.f), glm::vec2(0.f)};
    };

    const UIRect panel = getMenuPanelRect();

    const float padding = 48.f * MENU_SCALE;
    const float button_height = 76.f * MENU_SCALE;
    const float button_gap = 16.f * MENU_SCALE;

    return UIRect{
        glm::vec2(panel.position.x + padding,
                  panel.position.y + padding + index * (button_height + button_gap)),
        glm::vec2(panel.size.x - padding * 2.f, button_height)};
}

inline UIRect getTutorialInstructionRect()
{
    const float tutorial_ratio = 2.5f;
    return {{20.f, 20.f}, {1128.f / tutorial_ratio, 780.f / tutorial_ratio}};
}

inline UIRect getTutorialBackRect()
{
    return {{52.f, 263.f}, {190.f, 38.f}};
}

inline UIRect getTutorialNextRect()
{
    return {{249.f, 263.f}, {190.f, 38.f}};
}

inline UIRect getTutorialSkipRect()
{
    return {{window_width_px - 170.f, 96.f}, {150.f, 40.f}}; 
}

inline UIRect getTutorialGoalRect()
{
    return {{(window_width_px - 790.f) / 2.f, window_height_px - 104.f}, {790.f, 64.f}};
}

inline UIRect getTutorialTickRect()
{
    const UIRect goal = getTutorialGoalRect();
    return {goal.position + vec2(goal.size.x - 47.f, 17.f), {30.f, 30.f}};
}

inline UIRect getWeatherIconRect()
{
	return {{16.f + 80.f * 2.f + 6.f, 16.f}, {28.f * 2.f, 28.f * 2.f}};
}

inline UIRect getSaveDialogPanelRect()
{
    const glm::vec2 size(640.f, 300.f);
    const glm::vec2 screen(static_cast<float>(window_width_px), static_cast<float>(window_height_px));

    return {(screen - size) * 0.5f, size};
}

inline UIRect getSaveDialogButtonRect(int index, bool confirmation)
{
    const int button_count = confirmation ? 2 : 1;

    if (index < 0 || index >= button_count)
        return {glm::vec2(0.f), glm::vec2(0.f)};

    const UIRect panel = getSaveDialogPanelRect();
    const glm::vec2 button_size(240.f, 56.f);
    const float gap = 32.f;

    const float total_width = confirmation ? button_size.x * 2.f + gap : button_size.x;

    return {
        glm::vec2(
            panel.position.x + (panel.size.x - total_width) * 0.5f + index * (button_size.x + gap),
            panel.position.y + panel.size.y - 48.f - button_size.y),
        button_size};
}

/* Manual Panels*/
inline constexpr int MANUAL_PAGE_COUNT = 8;
inline constexpr int MANUAL_BACK_INDEX = MANUAL_PAGE_COUNT;
// 1.f: original fit; 0.75f: three quarters; 1.f / 3.f: one third.
inline constexpr float MANUAL_SCALE = 1.f;

inline UIRect getManualPanelRect()
{
    // All manual pages share this artwork size and sidebar layout
    const glm::vec2 artwork_size(1824.f, 1056.f);
    const glm::vec2 screen_size(window_width_px, window_height_px);
    const glm::vec2 available_size = screen_size - glm::vec2(40.f);
    const float scale = glm::min(available_size.x / artwork_size.x, available_size.y / artwork_size.y) * MANUAL_SCALE;

    const glm::vec2 size = artwork_size * scale;
    return {(screen_size - size) * 0.5f, size};
}

inline UIRect getManualButtonRect(int index)
{
    if (index < 0 || index > MANUAL_BACK_INDEX)
        return {glm::vec2(0.f), glm::vec2(0.f)};

    const UIRect panel = getManualPanelRect();
    const float scale = panel.size.x / 1824.f;
    const bool back = index == MANUAL_BACK_INDEX;
    const float y = back ? 888.f : 88.f + index * 88.f;
    const float height = back ? 88.f : 78.f;

    return {panel.position + glm::vec2(88.f, y) * scale, glm::vec2(360.f, height) * scale};
}

/* Home Page */
inline UIRect getHomePanelRect()
{
    const glm::vec2 screen(window_width_px, window_height_px);
    const glm::vec2 panel_position_ratio(0.325f, 0.255f);
    const glm::vec2 panel_size_ratio(0.35f, 0.64f);

    return {
        screen * panel_position_ratio,
        screen * panel_size_ratio};
}

inline UIRect getHomeButtonRect(int index)
{
    if (index < 0 || index >= 6)
        return {glm::vec2(0.f), glm::vec2(0.f)};

    const UIRect panel = getHomePanelRect();
    const glm::vec2 padding = panel.size * glm::vec2(0.1f, 0.07f);
    const float height = panel.size.y * 0.12f;
    const float gap = panel.size.y * 0.03f;

    return {panel.position + padding + glm::vec2(0.f, index * (height + gap)),
            glm::vec2(panel.size.x - padding.x * 2.f, height)};
}

/* Score History */
inline UIRect getScoreHistoryPanelRect()
{
    const glm::vec2 screen(window_width_px, window_height_px);
    const glm::vec2 available = glm::max(screen - glm::vec2(40.f), glm::vec2(1.f));
    const float scale = glm::min(1.f, glm::min(available.x / 640.f, available.y / 460.f));
    const glm::vec2 size = glm::vec2(640.f, 460.f) * scale;
    return {(screen - size) * 0.5f, size};
}

inline UIRect getScoreHistoryBackRect()
{
    const UIRect panel = getScoreHistoryPanelRect();
    const float scale = panel.size.x / 640.f;
    const glm::vec2 size = glm::vec2(240.f, 56.f) * scale;
    return {panel.position + glm::vec2((panel.size.x - size.x) * 0.5f, panel.size.y - 80.f * scale), size};
}

// Inventory popup
inline UIRect getInventoryPanelRect()
{
    const glm::vec2 size(760.f, 580.f);
    const glm::vec2 screen(window_width_px, window_height_px);
    return {(screen - size) * 0.5f, size};
}

inline constexpr int INVENTORY_GRID_COLUMNS = 8;

// item squares: 8 per row, under the title
inline UIRect getInventoryCellRect(int index)
{
    const UIRect panel = getInventoryPanelRect();
    const float cell = 72.f;
    const float gap = 12.f;
    const float grid_width = INVENTORY_GRID_COLUMNS * cell + (INVENTORY_GRID_COLUMNS - 1) * gap;

    const int col = index % INVENTORY_GRID_COLUMNS;
    const int row = index / INVENTORY_GRID_COLUMNS;
    return {panel.position + glm::vec2((panel.size.x - grid_width) * 0.5f + col * (cell + gap),
                                       96.f + row * (cell + gap)),
            glm::vec2(cell)};
}

// 0 = add to ring, 1 = remove from ring
inline UIRect getInventoryButtonRect(int index)
{
    if (index < 0 || index > 1)
        return {glm::vec2(0.f), glm::vec2(0.f)};

    const UIRect panel = getInventoryPanelRect();
    const glm::vec2 size(260.f, 50.f);
    const float gap = 30.f;
    const float total_width = size.x * 2.f + gap;
    return {panel.position + glm::vec2((panel.size.x - total_width) * 0.5f + index * (size.x + gap), panel.size.y - 90.f), size};
}

inline UIRect getInventoryCloseRect()
{
    const UIRect panel = getInventoryPanelRect();
    const glm::vec2 size(44.f, 44.f);
    return {panel.position + glm::vec2(panel.size.x - size.x - 24.f, 24.f), size};
}

// Inventory scrolling
inline constexpr int INVENTORY_VISIBLE_ROWS = 4;

inline float getInventoryGridBottom()
{
    const UIRect last_row = getInventoryCellRect((INVENTORY_VISIBLE_ROWS - 1) * INVENTORY_GRID_COLUMNS);
    return last_row.position.y + last_row.size.y;
}

inline UIRect getInventoryGridViewRect()
{
    const UIRect first = getInventoryCellRect(0);
    const UIRect last_column = getInventoryCellRect(INVENTORY_GRID_COLUMNS - 1);
    return {first.position,
            {last_column.position.x + last_column.size.x - first.position.x, getInventoryGridBottom() - first.position.y}};
}

inline UIRect getInventoryScrolledCellRect(int index, float scroll)
{
    UIRect cell = getInventoryCellRect(index);
    cell.position.y -= scroll;
    return cell;
}

inline float getInventoryMaxScroll(int item_count)
{
    if (item_count <= 0)
        return 0.f;
    const UIRect last = getInventoryCellRect(item_count - 1);
    return glm::max(0.f, last.position.y + last.size.y - getInventoryGridBottom());
}

/* Rating */
inline UIRect getEvaluationLetterPanelRect()
{
    const vec2 screen(window_width_px, window_height_px);
    const vec2 available = glm::max(screen - vec2(40.f), vec2(1.f));

    const float scale = glm::min(1.f, glm::min(available.x / 640.f, available.y / 420.f));

    const vec2 size = vec2(640.f, 420.f) * scale;

    return {(screen - size) * 0.5f, size};
}

inline UIRect getEvaluationLetterCloseRect()
{
    const UIRect panel = getEvaluationLetterPanelRect();
    const float scale = panel.size.x / 640.f;
    const vec2 size = vec2(200.f, 52.f) * scale;

    return {
        panel.position + vec2((panel.size.x - size.x) * 0.5f,panel.size.y - 80.f * scale),
        size
    };
}

//crafting layout (might make bigger tbh)
inline constexpr int CRAFTING_GRID_ROWS = 3;//rows shown pre-scroll
inline constexpr float CRAFTING_ICON_W = 48.f;
inline constexpr float CRAFTING_ICON_H = 56.f;
inline constexpr float CRAFTING_PLUS_GAP = 40.f;//"+" spacing for recipes

// bottom edge of the recipe grid, everything under it is placed from here
inline float getCraftingGridBottom()
{
    const UIRect last_row = getInventoryCellRect((CRAFTING_GRID_ROWS - 1) * INVENTORY_GRID_COLUMNS);
    return last_row.position.y + last_row.size.y;
}

//visible grid part (gets cut to this with gl cut its rlly cool)
inline UIRect getCraftingGridViewRect()
{
    const UIRect first = getInventoryCellRect(0);
    const UIRect last_column = getInventoryCellRect(INVENTORY_GRID_COLUMNS - 1);
    return {first.position,
            {last_column.position.x + last_column.size.x - first.position.x, getCraftingGridBottom() - first.position.y}};
}

inline UIRect getCraftingCellRect(int index, float scroll)
{
    UIRect cell = getInventoryCellRect(index);
    cell.position.y -= scroll;
    return cell;
}

inline float getCraftingMaxScroll(int recipe_count)
{
    if (recipe_count <= 0)
        return 0.f;
    const UIRect last = getInventoryCellRect(recipe_count - 1);
    return glm::max(0.f, last.position.y + last.size.y - getCraftingGridBottom());
}

inline constexpr float SCROLLBAR_WIDTH = 14.f;

// thin track just to the right of a scrolling view
inline UIRect getScrollbarTrackRect(const UIRect &view)
{
    return {{view.position.x + view.size.x + 12.f, view.position.y}, {SCROLLBAR_WIDTH, view.size.y}};
}

inline UIRect getScrollbarThumbRect(const UIRect &view, float scroll, float max_scroll)
{
    const UIRect track = getScrollbarTrackRect(view);
    const float content_height = view.size.y + max_scroll;
    const float thumb_height = max(30.f, track.size.y * view.size.y / content_height);
    const float progress = max_scroll > 0.f ? scroll / max_scroll : 0.f;
    return {{track.position.x, track.position.y + progress * (track.size.y - thumb_height)},
            {track.size.x, thumb_height}};
}

inline constexpr float CRAFTING_SCROLL_SPEED = 40.f; //(can adjust scroll sensitivity)

inline float getCraftingTitleY() { return getCraftingGridBottom() + 40.f; }
inline float getCraftingBodyY() { return getCraftingTitleY() + 26.f; }

inline UIRect getCraftingIngredientRect(int index)
{
    const float left = getInventoryCellRect(0).position.x; // lines up with the grid
    return {glm::vec2(left + index * (CRAFTING_ICON_W + CRAFTING_PLUS_GAP), getCraftingBodyY() + 24.f),
            glm::vec2(CRAFTING_ICON_W, CRAFTING_ICON_H)};
}

inline UIRect getCraftingButtonRect()
{
    UIRect button = getInventoryButtonRect(0);
    const UIRect ingredients = getCraftingIngredientRect(0);
    button.position.y = ingredients.position.y + ingredients.size.y + 30.f;
    return button;
}

inline UIRect getCraftingPanelRect()
{
    UIRect panel = getInventoryPanelRect();
    const UIRect button = getCraftingButtonRect();
    panel.size.y = button.position.y + button.size.y + 40.f - panel.position.y;
    return panel;
}

/* Crow Dialogue */
inline constexpr float CROW_DIALOGUE_SCALE = 0.5f;

inline UIRect getCrowDialoguePanelRect()
{
    const glm::vec2 size = glm::vec2(1728.f, 508.f) * CROW_DIALOGUE_SCALE;
    return {{(window_width_px - size.x) * 0.5f, window_height_px - size.y - 24.f}, size};
}

inline UIRect getCrowDialogueNameRect()
{
    const UIRect panel = getCrowDialoguePanelRect();
    const glm::vec2 size = glm::vec2(280.f, 96.f) * CROW_DIALOGUE_SCALE * 2.f * 0.6f;
    return {panel.position + glm::vec2(44.f, -size.y * 0.5f), size};
}

inline UIRect getCrowDialogueBodyRect()
{
    const UIRect panel = getCrowDialoguePanelRect();
    return {panel.position + glm::vec2(88.f, 116.f) * CROW_DIALOGUE_SCALE,
            glm::vec2(1552.f, 192.f) * CROW_DIALOGUE_SCALE};
}

inline UIRect getCrowDialogueSkipRect()
{
    const UIRect panel = getCrowDialoguePanelRect();
    const glm::vec2 size = glm::vec2(280.f, 96.f) * CROW_DIALOGUE_SCALE * 2.f * 0.6f;
    return {panel.position + glm::vec2(panel.size.x - 44.f - size.x, -size.y * 0.5f), size};
}

inline UIRect getCrowDialogueArrowRect()
{
    const UIRect panel = getCrowDialoguePanelRect();
    return {panel.position + glm::vec2(panel.size.x - 44.f - 80.f, 388.f * CROW_DIALOGUE_SCALE),
            glm::vec2(40.f, 32.f) * CROW_DIALOGUE_SCALE};
}

inline constexpr int OPTIONS_BUTTON_COUNT = 7; 


inline UIRect getOptionsPanelRect()
{
    const glm::vec2 screen(window_width_px, window_height_px);
    const glm::vec2 size(640.f, 50.f + OPTIONS_BUTTON_COUNT * 62.f + 30.f);
    return {(screen - size) * 0.5f, size};
}

inline UIRect getOptionsButtonRect(int i)
{
    const UIRect panel = getOptionsPanelRect();
    return {panel.position + glm::vec2(120.f, 50.f + i * 62.f), {400.f, 56.f}}; 
}

inline UIRect getGameFitRect(glm::vec2 screen)
{
    const glm::vec2 game(window_width_px, window_height_px);
    const float scale = glm::min(screen.x / game.x, screen.y / game.y);
    const glm::vec2 size = game * scale;
    return {(screen - size) * 0.5f, size};
}