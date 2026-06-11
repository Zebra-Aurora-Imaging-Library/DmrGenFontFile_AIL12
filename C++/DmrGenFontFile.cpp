///////////////////////////////////////////////////////////////////////////////
// Aurora Imaging Library
// Filename:    DmrGenFontFile.cpp
//
// Description: This program helps users to generate a new Dot Matrix Reader
//              (SureDotOCR®) font file interactively.
//
// © 1992-2026 Zebra Technologies Corp. and/or its affiliates
// All Rights Reserved
///////////////////////////////////////////////////////////////////////////////

#include <AIL.h>
#include "../../DmrUtil/C++/FontUtil.h"
#include "../../DmrUtil/C++/CharacterCreator.h"
#include "../../DmrUtil/C++/VisualizeFont.h"

#if M_AIL_USE_LINUX
#include <iostream>
#include <string>
#include <locale>
#include <codecvt>
#else
#include <tchar.h>
#endif

//****************************************************************************
// Utility functions.
//****************************************************************************

// Function that gets a user font size.
AIL_INT GetFontSize(AIL_CONST_TEXT_PTR SizeType);

// Function that removes any repeating characters.
#if M_AIL_USE_LINUX
std::u32string RemoveRepeatingChar(std::u32string Characters);
#else
mstring RemoveRepeatingChar(mstring Characters);
#endif

//****************************************************************************
// Constants.
//****************************************************************************

// Maximum length of the string to read.
static const AIL_INT STRING_LENGTH_MAX = 255;

//****************************************************************************
// Example description.
//****************************************************************************
void PrintHeader()
   {
   MosPrintf(AIL_TEXT("[EXAMPLE NAME]\n")
             AIL_TEXT("DmrGenFontFile\n\n")
             AIL_TEXT("[SYNOPSIS]\n")
             AIL_TEXT("This program helps create new Dot Matrix Reader \n")
             AIL_TEXT("(SureDotOCR) font files (.mdmrf) interactively.\n\n"));
   }

int MosMain()
   {
   PrintHeader();

   AIL_ID   AilApplication,    // Application identifier. 
            AilSystem;         // System identifier.      

   AIL_TEXT_CHAR Characters[STRING_LENGTH_MAX] = AIL_TEXT("");

   // Allocate the application.
   MappAlloc(M_NULL, M_DEFAULT, &AilApplication);

   // Alloc the system
   MsysAlloc(M_DEFAULT, M_SYSTEM_HOST, M_DEFAULT, M_DEFAULT, &AilSystem);

   // Allocate a dmr context to stream the font.
   AIL_ID AilDmrContext = MdmrAlloc(AilSystem, M_DOT_MATRIX, M_DEFAULT, M_NULL);

   // Ask User to press any key to create a font file or to press 'e' to exit.
   AIL_TEXT_CHAR MyChar = ' ';

   while(MyChar != 'e' || MyChar != 'E')
      {
      MosPrintf(AIL_TEXT("Press 'E' to exit or press any other key to create a new font.\n\n"));

      // Get the last character.
      MyChar = (AIL_TEXT_CHAR)MosGetch();

      if (MyChar == 'e' || MyChar == 'E')
         break;

      // Ask user the font size of the application.
      AIL_INT FontSizeX = GetFontSize(AIL_TEXT("columns"));
      AIL_INT FontSizeY = GetFontSize(AIL_TEXT("rows"));

      // Add the font and set the size.
      MdmrControl(AilDmrContext, M_FONT_ADD, M_DEFAULT);
      MdmrControlFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT, M_NULL,
                      M_FONT_SIZE_COLUMNS, (AIL_DOUBLE)FontSizeX, M_NULL);
      MdmrControlFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT, M_NULL,
                      M_FONT_SIZE_ROWS, (AIL_DOUBLE)FontSizeY, M_NULL);
      MosPrintf(AIL_TEXT("The Dot Matrix size is %d rows x %d columns.\n\n"),
                FontSizeY, FontSizeX);

      bool AddCharacter = true;

      // Create the character creator.
      CCharCreator* pCharCreator = new CCharCreator(AilSystem, FontSizeX, FontSizeY);

      while(AddCharacter)
         {
         // Ask the user the character to create in the font.
         MosPrintf(AIL_TEXT("Type a character or string of characters to add, ")
                   AIL_TEXT("then press any key: "));
#if M_AIL_USE_LINUX
         std::string InputCharacters;
         std::cin >> InputCharacters;
         std::wstring_convert<std::codecvt_utf8<char32_t>, char32_t> utf32conv;
         std::u32string CharactersString = utf32conv.from_bytes(InputCharacters);
#else
         _tscanf_s(AIL_TEXT("%s"), Characters, (unsigned int) _countof(Characters));
         mstring CharactersString = Characters;
#endif
         MosPrintf(AIL_TEXT("\n"));


         if (CharactersString.size() == 0)
            continue;

         // Remove any repeating characters.
         if (CharactersString.size() > 1)
            CharactersString = RemoveRepeatingChar(CharactersString);

         for (AIL_UINT i = 0; i < CharactersString.size(); i++)
            {
            // Verify if the character is unique in the font file.
#if M_AIL_USE_LINUX
            mstring CharName = utf32conv.to_bytes(CharactersString[i]);
#else
            mstring CharName = CharactersString.substr(i, 1);
#endif
            AIL_INT NbChars = MdmrInquireFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT,
                                              M_NULL, M_NUMBER_OF_CHARS, M_NULL);
            if (NbChars > 0)
               {
               AIL_INT CharIndex = MdmrInquireFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT,
                                                   CharName.c_str(), M_CHAR_INDEX_VALUE, M_NULL);
               if (CharIndex != M_INVALID)
                  {
                  MosPrintf(AIL_TEXT("The CharValue %c is already defined in the font.\n\n"),
                            Characters[i]);
                  continue;
                  }
               }

            // Add a uninitialized character in the font.
            vector<AIL_UINT8> DotChar(FontSizeX * FontSizeY, 0xFF);
            MdmrControlFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT, CharName.c_str(),
                            M_CHAR_ADD, M_DEFAULT, &DotChar[0]);

            // Get the hexadecimal char name.
            mstring CharHexName;
            FontUtil::GetCharName(AilDmrContext, CharName.c_str(), M_HEX_UTF16_FOR_ALL,
                                  &CharHexName);

            // Let the user create the character. Replace if not empty.
            if (pCharCreator->CreateCharacterInteractive(CharName.c_str(), CharHexName.c_str(), true))
               {
               // Put the modified character in the font.
               MdmrControlFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT, CharName.c_str(),
                  M_CHAR_TEMPLATE, M_DEFAULT, &(pCharCreator->DotCharMatrix())[0]);
               }
            else
               {
               // Remove the character from the font.
               MdmrControlFont(AilDmrContext, M_FONT_INDEX(0), M_DEFAULT, CharName.c_str(),
                  M_CHAR_DELETE, M_DEFAULT, M_NULL);

               MosPrintf(AIL_TEXT("Unable to add new character because it was empty.\n\n"));
               }
            }

         // Display all the character font in a single display.
         CVisualizeFont DisplayFont(AilSystem, AilDmrContext);
         DisplayFont.VisualizeFont();

         // Ask if the user wants to add another character/characters.
         MosPrintf(AIL_TEXT("Press 'A' to add other characters or any ")
                   AIL_TEXT("other key to continue.\n\n"));

         // Get the last character.
         MyChar = (AIL_TEXT_CHAR)MosGetch();

         if (MyChar != AIL_TEXT('a') && MyChar != AIL_TEXT('A'))
            AddCharacter = false;
         }
      delete pCharCreator;

      // Export the font.
      FontUtil::ExportFont(AilDmrContext, 0);

      // Remove the font.
      MdmrControl(AilDmrContext, M_FONT_DELETE, M_FONT_INDEX(0));
      }

   // Free the dmr context.
   MdmrFree(AilDmrContext);

   // Free system and application.
   MsysFree(AilSystem);
   MappFree(AilApplication);

   return 0;
   }

//****************************************************************************
// RemoveRepeatingChar. Removes any repeating characters.
//****************************************************************************
#if M_AIL_USE_LINUX
std::u32string RemoveRepeatingChar(std::u32string Characters)
   {
   std::u32string UniqueCharacters;

   for (AIL_UINT i = 0; i < Characters.size(); i++)
      {
      if (UniqueCharacters.find_first_of(Characters[i]) == std::u32string::npos)
         UniqueCharacters += Characters[i];
      }

   return UniqueCharacters;
   }
#else
mstring RemoveRepeatingChar(mstring Characters)
   {
   mstring UniqueCharacters = AIL_TEXT("");

   for (AIL_UINT i = 0; i < Characters.size(); i++)
      {
      if (UniqueCharacters.find_first_of(Characters[i]) == mstring::npos)
         UniqueCharacters += Characters[i];
      }

   return UniqueCharacters;
   }
#endif

//****************************************************************************
// GetFontSize. Asks the user for a font size.
//****************************************************************************
AIL_INT GetFontSize(AIL_CONST_TEXT_PTR SizeType)
   {
   char InputStream[STRING_LENGTH_MAX] = "";
   int FontSize = 0;
   while ((FontSize <= 0) || (FontSize > 100))
      {
      MosPrintf(AIL_TEXT("Enter the matrix number of %s: "), SizeType);
#if M_AIL_USE_LINUX
      fgets(InputStream, sizeof(InputStream), stdin);
      sscanf(InputStream, "%d", &FontSize);
#else
      fgets(InputStream, sizeof(InputStream), stdin);
      sscanf_s(InputStream, "%d", &FontSize);
#endif
      if ((FontSize <= 0) || (FontSize > 100))
         {
         MosPrintf(AIL_TEXT("Invalid value...\n"));         
         }
      }

   MosPrintf(AIL_TEXT("\n"));
   return (AIL_INT) FontSize;
   }
