#ifdef PS_TEXT_RENDER_CORE_TEXT

#include "core-text-text-render.hh"
#include <ps/canvas/canvas.hh>

#include <algorithm>
#include <cstdint>

#include <Foundation/Foundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>

namespace Ps {
  namespace Backend {

    std::string CoreTextTextRender::name() const
    {
      return "CoreTextTextRender";
    }

    bool CoreTextTextRender::render(const std::string& text,
                                    const TextLayoutDescription& desc,
                                    void* user_data) const
    {
      Size bounds = desc.bounds.ceil();

      NSString* utf8 = [NSString stringWithUTF8String: text.c_str()];

      CFMutableAttributedStringRef str = CFAttributedStringCreateMutable(kCFAllocatorDefault, 0);
      CFAttributedStringReplaceString(str, CFRangeMake(0, 0), (CFStringRef)utf8);

      CFRange full_range = CFRangeMake(0, CFAttributedStringGetLength(str));

      /* Font size and family */
      NSString* font_name = [NSString stringWithUTF8String: desc.font_name.c_str()];
      CTFontRef corefont = CTFontCreateWithName((CFStringRef)font_name, desc.font_size, NULL);

      /* weight and style */
      CTFontSymbolicTraits traits = 0;
      if (desc.font_weight == FONT_WEIGHT_BOLD)
        traits |= kCTFontTraitBold;
      if (desc.font_style == FONT_STYLE_ITALIC)
        traits |= kCTFontTraitItalic;

      CTFontRef font = CTFontCreateCopyWithSymbolicTraits(corefont,
                                                          desc.font_size,
                                                          0, traits, traits);
      if (font) {
        CFRelease(corefont);
      } else {
        font = corefont;
      }
      
      CFAttributedStringSetAttribute(str, full_range, kCTFontAttributeName, font);

      /* color */
      CGColorSpaceRef colorspace = CGColorSpaceCreateDeviceRGB();
      CGFloat foreground_color_components[] = { desc.text_color.r(), desc.text_color.g(),
                                                desc.text_color.b(), desc.text_color.a()} ;

      CGColorRef color = CGColorCreate(colorspace, foreground_color_components);
      CFAttributedStringSetAttribute(str, full_range, kCTForegroundColorAttributeName, color);
      CGColorRelease(color);

      /* Alignment and line-spacing  */
      CTTextAlignment al = kCTTextAlignmentNatural;
      switch (desc.text_alignment) {
        case TEXT_ALIGN_CENTER:  al = kCTTextAlignmentCenter;    break;
        case TEXT_ALIGN_LEFT:    al = kCTTextAlignmentLeft;      break;
        case TEXT_ALIGN_RIGHT:   al = kCTTextAlignmentRight;     break;
        case TEXT_ALIGN_JUSTIFY: al = kCTTextAlignmentJustified; break;
        case TEXT_ALIGN_NATURAL: al = kCTTextAlignmentNatural;   break;
      }


      CTParagraphStyleSetting pstyle_s[] = {{ kCTParagraphStyleSpecifierAlignment, sizeof(al), &al} };
      CTParagraphStyleRef pstyle = CTParagraphStyleCreate(pstyle_s, sizeof(pstyle_s) / sizeof(*pstyle_s));
      CFAttributedStringSetAttribute(str, full_range, kCTParagraphStyleAttributeName, pstyle);
      CFRelease(pstyle);



      /* Get to work! */
      CTFramesetterRef framesetter = CTFramesetterCreateWithAttributedString(str);

      CGSize limits = CGSizeMake(CGFLOAT_MAX, CGFLOAT_MAX);
      if (bounds == Size::zero()) {
        ;
      } else if (bounds.w > 0 && bounds.h == 0) {
        limits.width = bounds.w;
      } else if (bounds.w > 0 && bounds.h > 0) {
        limits = CGSizeMake(bounds.w, bounds.h);
      }

      CGSize actualcg =
        CTFramesetterSuggestFrameSizeWithConstraints(framesetter,
                                                     CFRangeMake(0, 0), 0,
                                                     limits, 0);
      if (actualcg.width == 0 || actualcg.height == 0) {
        actualcg = CGSizeMake(bounds.w, bounds.h);
      }

      Size actual = Size(actualcg.width, actualcg.height).ceil();

      CGMutablePathRef path = CGPathCreateMutable();
      CGPathAddRect(path, 0, CGRectMake(0,0, actual.w, actual.h));
      CTFrameRef frame = CTFramesetterCreateFrame(framesetter,
                                                  CFRangeMake(0, 0), path, NULL);
      CGPathRelease(path);


      std::vector<uint32_t> backing_store(actual.w * actual.h * 4);

      CGContextRef context = CGBitmapContextCreate(&backing_store[0],
                                                   actual.w,
                                                   actual.h,
                                                   8, actual.w * 4,
                                                   colorspace,
                                                   kCGImageAlphaPremultipliedFirst
                                                    | kCGBitmapByteOrder32Host);
      CFRelease(str);
      CGColorSpaceRelease(colorspace);
      
      CGContextSetTextMatrix(context, CGAffineTransformIdentity);

      CGContextSetFontSize(context, CTFontGetSize(font));
      CGContextSetFillColor(context, foreground_color_components);
      CFRelease(font);


      CTFrameDraw(frame, context);


      CFRelease(frame);
      CFRelease(framesetter);
      CGContextRelease(context);


      Size output_size(std::max(actual.w, std::ceil(desc.bounds.w)),
                       std::max(actual.h, std::ceil(desc.bounds.h)));


      Canvas surface((unsigned char*)&backing_store[0],
                      actual, 4 * actual.width(),
                      Canvas::FORMAT_ARGB8888);

      TextRenderResult result(&surface, output_size);
      emit(TextRenderEvent(result, user_data));

      return true;
    }
    
  }
}

#endif