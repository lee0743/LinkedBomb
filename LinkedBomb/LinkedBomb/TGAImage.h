#pragma once

#include <stdint.h>

#pragma pack(push, 1)
struct TGAHeader
{
	int8_t IDLength;
	int8_t ColorMapType;
	int8_t ImageType;
	int16_t ColorMapFirst;
	int16_t ColorMapLength;
	int8_t ColorMapBits;

	int16_t XOrigin;
	int16_t YOrigin;
	uint16_t Width;
	uint16_t Height;
	int8_t Bits;
	int8_t Descriptor;
};
#pragma pack(pop)

class TGAImage
{
public:
	TGAImage();
	~TGAImage();
	bool LoadTGA(const char* filename);
	const char* GetImage() const;
	uint16_t GetWidth() const;
	uint16_t GetHeight() const;
	uint32_t GetPixel(uint32_t x, uint32_t y) const;
private:
	char* m_pImage;
	uint16_t m_width;
	uint16_t m_height;
};

bool Write24BitsTGAImage(const char * filename, const char * pixels, const uint16_t width, const uint16_t height);
bool ExportSpriteListFromTGA(const char* filename, char** ppOutSprite, const size_t numSprite, const size_t spriteSize);
