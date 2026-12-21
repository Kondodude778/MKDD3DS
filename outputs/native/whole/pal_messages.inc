    static_assert(sizeof(Header)==32 && sizeof(Inf)==16 && sizeof(Entry)==8);
    static u32 word(u32 v) { return __builtin_bswap32(v); }
    static u16 half(u16 v) { return __builtin_bswap16(v); }
    u32 getColor(void *resource,int index) {
        const BMC *p=(const BMC *)resource;
        if (!p || (unsigned)index>=256 || word(p->header.signature)!='MGCL' ||
            word(p->header.dataType)!='bmc1' || word(p->header.dataSize)!=1088 ||
            word(p->colorTable.header.kind)!='CLT1' || half(p->colorTable.numColors)!=256)
            return 0xffffffff;
        return word(p->colorTable.entries[index]);
    }
    void readBmg(void *resource) {
        mInfoPtr=nullptr;
        mDataPtr=nullptr;
        Header *h=(Header *)resource;
        if (!h || word(h->signature)!='MESG' || word(h->dataType)!='bmg1' ||
            word(h->numBlocks)!=2 || word(h->dataSize)<sizeof(Header)) return;
        unsigned left=word(h->dataSize)-sizeof(Header);
        u8 *p=(u8 *)(h+1);
        Inf *info=nullptr;
        Block *data=nullptr;
        for (int i=0;i<2;i++) {
            if (left<sizeof(Block)) return;
            Block *b=(Block *)p;
            unsigned size=word(b->size);
            if (size<sizeof(Block) || (size&3) || size>left) return;
            if (word(b->kind)==BLOCK_KIND_INF) {
                info=(Inf *)p;
                if (size<sizeof(Inf) || half(info->entrySize)!=sizeof(Entry) ||
                    half(info->numEntries)>(size-sizeof(Inf))/sizeof(Entry)) return;
            } else if (word(b->kind)==BLOCK_KIND_DAT) data=b;
            p+=size;
            left-=size;
        }
        if (data && info) { mInfoPtr=info; mDataPtr=data; }
    }
    static const Entry *entry(void *resource,int idx) {
        readBmg(resource);
        return mInfoPtr && (unsigned)idx<half(mInfoPtr->numEntries) ? &mInfoPtr->entries[idx] : nullptr;
    }
    u8 getDefaultColor(void *resource) {
        readBmg(resource);
        return mInfoPtr ? mInfoPtr->defaultColor : 0;
    }
    u16 getRate(void *resource,int idx) {
        auto e=entry(resource,idx);
        return e ? half(e->rate) : 100;
    }
    s8 getCharSpace(void *resource,int idx) {
        auto e=entry(resource,idx);
        return e ? e->charSpace : 0;
    }
    char *getMessage(void *resource,int idx) {
        static char empty[1];
        auto e=entry(resource,idx);
        if (!e) return empty;
        unsigned offset=word(e->offset),size=word(mDataPtr->size)-sizeof(Block);
        // Escape records contain zero bytes, so skip their full declared size.
        for (unsigned i=offset;i<size;) {
            u8 ch=mDataPtr->data[i];
            if (!ch) return (char *)mDataPtr->data+offset;
            if (ch!=0x1a) { ++i; continue; }
            if (size-i<5) break;
            unsigned n=mDataPtr->data[i+1];
            if (n<5 || n>size-i) break;
            i+=n;
        }
        return empty;
    }
