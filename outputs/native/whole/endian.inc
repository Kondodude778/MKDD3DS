// BTI and embedded TEX1 records share the same on-disc layout, including
// runtime-constructed headers passed back through the same resource API.
template<class T> struct DDBig {
    T raw;
    static T swap(T n) {
        if constexpr(sizeof(T)==2)return (T)__builtin_bswap16((unsigned short)n);
        else return (T)__builtin_bswap32((unsigned)n);
    }
    operator T() const {return swap(raw);}
    DDBig &operator=(T n){raw=swap(n);return *this;}
};
