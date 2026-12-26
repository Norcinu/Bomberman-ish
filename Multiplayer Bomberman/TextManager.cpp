#include "TextManager.h"
#include <iostream>
#include <cassert>

TextManager::TextManager(void) : font(nullptr), font_size(12)
{
}

TextManager::~TextManager(void)
{
    for(text_info_itor it = ui_text.begin(); it != ui_text.end(); ++it)
    {
        delete *it;
    }

    if (font != nullptr)
    {
        TTF_CloseFont(font);
        TTF_Quit();
    }

    font = nullptr;
}

bool TextManager::Initialise( const std::string& font_file )
{
    if (TTF_Init() != 0)
    {
        return false;
    }
    font = TTF_OpenFont(font_file.c_str(), font_size);
    
    if (font == nullptr)
    {
        std::cerr << "Error opening font file : " << font_file << std::endl;
        TTF_Quit();
        return false;
    }

    return true;
}

void TextManager::AddMessage( const std::string& msg, int x, int y )
{
    TextInfo * info = new TextInfo(msg, x, y);
    info->font_colour = {0, 128, 0, 255};
    info->background_colour = {0, 0, 0, 255};
    
    ui_text.push_back(info);
}

void TextManager::Render(SDL_Surface * screen)
{
    assert (screen != nullptr);

    if (font == nullptr)
    {
        return;
    }

    SDL_Surface * text_area;
    SDL_Rect position;

    for (text_info_const_itor it = ui_text.begin(); it != ui_text.end(); ++it)
    {
        text_area = TTF_RenderText_Shaded(font, (*it)->message.c_str(),  
            (*it)->font_colour, (*it)->background_colour);
        if (text_area == nullptr)
        {
            continue;
        }
    
       /* text_area = TTF_RenderText_Blended(font, (*it)->message.c_str(),  
            (*it)->font_colour);*/

        position.x = (*it)->position_x;
        position.y = (*it)->position_y;

        SDL_BlitSurface(text_area, NULL, screen, &position);
        SDL_FreeSurface(text_area);
    }
}

