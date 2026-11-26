SECTIONS
{
  /* Between _sbss and _ebss so the reset handler still clears these buffers. */
  TouchGFX_Framebuffer (NOLOAD) :
  {
    *(TouchGFX_Framebuffer)
    *(TouchGFX_ScratchbufferA)
    *(TouchGFX_ScratchbufferB)
  }
}
INSERT BEFORE .bss;

ASSERT(ADDR(TouchGFX_Framebuffer) >= _sbss &&
       ADDR(TouchGFX_Framebuffer) + SIZEOF(TouchGFX_Framebuffer) <= _ebss,
       "TouchGFX buffers must be inside the startup zero-fill range");
