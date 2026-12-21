#include <csc_enc.h>
#include <csc_stdio.h>
#include <array>
#include <cassert>
#include <random>

using Data = std::array<uint8_t, 76543>;

static void roundTrip(const Data &data, uint32_t raw, uint32_t block, uint32_t dict = 32768) {
    FILE *in = tmpfile();
    FILE *packed = tmpfile();
    FILE *out = tmpfile();
    assert(in && packed && out);
    assert(fwrite(data.data(), 1, data.size(), in) == data.size());
    rewind(in);

    CSCProps props;
    CSCEncProps_Init(&props, dict, 2);
    props.raw_blocksize = raw;
    props.csc_blocksize = block;
    FileInput source{{FileInput::read}, in};
    FileOutput encoded{{FileOutput::write}, packed};
    auto enc = CSCEnc_Create(&props, &encoded, nullptr);
    assert(enc && CSCEnc_Encode(enc, &source, nullptr) == 0);
    assert(CSCEnc_Encode_Flush(enc) == 0);
    CSCEnc_Destroy(enc);
    fclose(in);

    rewind(packed);
    FileInput compressed{{FileInput::read}, packed};
    FileOutput decoded{{FileOutput::write}, out};
    auto dec = CSCDec_Create(&props, &compressed, nullptr);
    assert(dec && CSCDec_Decode(dec, &decoded, nullptr) == 0);
    CSCDec_Destroy(dec);
    fclose(packed);

    rewind(out);
    Data restored;
    assert(fread(restored.data(), 1, restored.size(), out) == data.size());
    assert(restored == data && fgetc(out) == EOF);
    fclose(out);
}

int main() {
    // Cross dictionary boundaries with stored, low-alphabet and repeating data.
    Data data;
    std::mt19937 rng(23);
    for (size_t i = 0; i < data.size(); ++i)
        data[i] = i < 16500 ? rng() : i < 43678 ? rng() % 8 : i % 11;
    for (auto raw : {31, 1024, 8192, 16387, 76400})
        for (auto block : {5, 7, 8, 9, 13, 64, 255, 4096})
            roundTrip(data, raw, block);

    // Exercise the eight-bit literal tree boundary with the large dictionary model too.
    for (auto block : {7, 8, 9})
        roundTrip(data, 16387, block, 4 * 1024 * 1024);
}
