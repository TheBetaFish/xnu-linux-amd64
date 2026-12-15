static int flush_screen(int fd)
{
    for (int y=0;y<ROWS;y++) {
        int x=0;
        while (x<COLS) {
            if (cell(x,y)==shown[y][x]) { ++x; continue; }
            int start=x;
            while (x<COLS && x-start<CELLS && cell(x,y)!=shown[y][x]) ++x;
            int width=(x-start)*8;
            for (int j=start;j<x;j++) {
                unsigned char ch=cell(j,y);
                for (int r=0;r<16;r++) {
                    unsigned bits=iso_font[16*(ch&127)+r];
                    if (ch&128) bits^=255;
                    for (int b=0;b<8;b++)
                        tile.pixels[r*width+8*(j-start)+b]=(bits&(1u<<b))?0xd3f1ee:0x101a25;
                }
            }
            tile.req.box=(struct xfb_box){8*start,16*y,width,16};
            long rc=CTL_FB(fd,XFB_PUT,&tile);
            if (rc<0) return report("XFB_PUT",rc);
            for (int j=start;j<x;j++) shown[y][j]=cell(j,y);
        }
    }
    return 0;
}

