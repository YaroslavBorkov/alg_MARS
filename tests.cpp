#include "mars.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

using mars::Mars;
using mars::formatHexBlock;
using mars::parseHexBlock;
using mars::parseHexKey;
using mars::parseTextBlock;

struct TableVectors {
    unsigned keyBits;
    std::string_view firstPlaintext;
    std::array<std::string_view, 40> ciphertexts;
};

// IBM ecb_tbl.txt, все три группы по 40 записей.
// Ключи нулевые. После I=1 открытый блок каждой записи равен эталонному CT предыдущей.
constexpr TableVectors tableVectors[] = {
    {128, "00000000000000000000000000000000", {
        "DCC07B8DFB0738D6E30A22DFCF27E886", "33CAFFBDDC7F1DDA0F9C15FA2F30E2FF",
        "62D0D531FD18BAC77177CEB2395EF18F", "FC444017478822797D800F790622D77B",
        "D584ED203C50582BCBF74B0469417EDC", "7134D3EF595D573FE88E18CE5CB2E612",
        "9172072F22CFC72234A7697D73412DB9", "06B0DDCAAE6EA44BD0C509CE2BC838AC",
        "77512E7A4A90D6D5CD66637DEEF1FD52", "8BC4E466ABE0E2F8FD76019B8237F36E",
        "77D40822866C0DD51E0594AA81E5F1B5", "B8AB0608C7976E1D8F57B2BA493C7503",
        "ED4AFE77CE3A2F8C00D0A5E4FDF23426", "1B52C34EDB3826E2BF564E4E3A8C9FA6",
        "AE7E643A355B4847D4F1DBD126518993", "3E144191008102E869184D9714BAE7CF",
        "89ABFA208A52F85CA60F296CE99FC97A", "FA092A3DD37EF94837715BBC72C9008F",
        "8A2288E53B2F0DD376ED385911BB4BB9", "0CD12B0AEC2BA1C57F06E268A4BF5966",
        "0B86524D05D0963C1BDF538290156686", "79031361A2E423A7C4D1613C3873C0A0",
        "DD66BC447E835A9F426D0A2267850461", "4294DCCF31F54E693179449F25B514CC",
        "0A402C1A0F2EB568EDB7252AFDA4192B", "FFACF106A37C74D17009E2566E611BE0",
        "99E058DA9540E6B5C5A869CB9204010B", "8D616AB19B75842DC5EF102CE4BB2A51",
        "06C7C640672895C3CCFD52DB2CD9D51B", "EB2B67E27ABCB5C06DA3D3EECEC8A25B",
        "62EC35DC05A0BA40FE5D33A0B974C152", "A4CB55D7881ACC44F868C8BCFE098091",
        "5CEE73CEBCAA22DF78C8C9FB8A47E5D3", "62FCD19C3AC4370A4CC58AA619B0EA2F",
        "3583E618DAC3CE4347FD0E8AE6D6F5E9", "2B307B42E0B9EF2D2EC3EEA07D339A87",
        "29A212AF4220054975D7C2AE9242AFA8", "67D5BD878FF66CDB33A4DD07EB634F91",
        "53944CA7C3BBBBE32C9BA9D8A8B765D6", "9213B43D06D0AB7ECCC5CA751C5DBAA8",
    }},
    {192, "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA", {
        "97778747D60E425C2B4202599DB856FB", "885C6C280610DA436936E3C5AEEB9512",
        "749935A9971B7060043018F95329A530", "05F0D089DE79801B3BE3D3D1361628DD",
        "35F8044736D1FF4142460E4E72610700", "B7028947854FE0C670E1E7416C2803DC",
        "D4F8A703F24F7E0AC5807EADADCA8CC9", "77F1D30164CD2984C52ACEC02CAE2CD9",
        "CE509EEFF43FB5C22A9756B023573775", "B9D5ACCA79E9719979DA1E657C391F07",
        "9E3B2E46FC6E2D71D46AF0D5CF36B456", "D8104637E81C52CCEFB0AFE87F4BAF85",
        "C7F9AF5B41E9EB5387DB1D122E483F0E", "D7ACF96A441BB267B591FBCEECB0494F",
        "DA2234B06D83F32064A78AD3C5303D73", "70EF6DCDD349CD7F1D1A0EB3CB18C8C7",
        "DA093FB2C0F00258D8D9F216C91C0C9C", "26EAEEAE8FBE4835E5C43CBF3249CBB6",
        "35692A1CC8E9FBB99DEE2AD149EE7F33", "6929CAD6052F809A2850D7E754C11C8D",
        "5F4E499D26ED1D290D9A187FB7B7FB14", "BC5B30B2BAE077710A9DF5686794965F",
        "41661F98160A6556815A15B1C1C2E080", "EC2E71697E742ABDBB5FE516E50DBAD5",
        "CB104FF2203633E97573D308923C7AE9", "C47B77D5FAD3535CFAE0BE60B48C741E",
        "BCA5C36E33821A60CAF6E2DA72956C5E", "B780AA350F6EFB3B805E505A2D32249F",
        "8857D872D91FE8937E292C8948C0AF24", "4FCF851C845CBD7D7C528F55B8E84662",
        "BDDEE7D374D810E3658670F46054F99B", "16A4F2C3A95B296FBB7F8DEC6F70A9D0",
        "2583F970ED6970C6D0963015D67217B6", "0E7BB2CDF9CD553709D2BE4E9497D2F3",
        "A6D82EE721AAF1BA1BC3EBD8C75ABA9F", "C1211304A35315EC827DAE80B3F29BBB",
        "4F0842F2D9EA5CD1AB743A8626DA6BE7", "BF39E62B863AFFFAD3DEE960962E03AE",
        "147C3CB084958D3FBB9D4223D3126BF3", "6E76BEF9304B115EFC1C9002FBB848A0",
    }},
    {256, "62E45B4CF3477F1DD65063729D9ABA8F", {
        "0F4B897EA014D21FBC20F1054A42F719", "9A4D42A7F27D42E542286ACF6650CF8A",
        "5E5F71257B5156C075FDC4BCBE996527", "5A8112FB681B184766069A229BC0E1B6",
        "2169853AD199721728B2F41FF6C3F316", "FD3954D96EF5B4078F5C301BAF15A3DE",
        "DB1F3D03E0012505E354B2F4D7C7A255", "375CECE4E897512373B86A82A6A660D5",
        "4CDA1DDDD8849D47609D7D9803FD67D6", "20A6C90C54A118487C173AE3166EF219",
        "F4A0164DFC1F38E967F3DDE74B7B0CAD", "638D1B47820C0FD0A1BFA5FB05AE9087",
        "CDE141CD9E784912B6BEFD62003FE253", "84276E8EB17CB38307F3ACFE9480A771",
        "27BA4090E1929A7E65D0C5078039A677", "264E4F150552D0D5F81583635189EED1",
        "F052005B58BE2C8981575BA5C31D812C", "807E73C57A18CA88CA0F58C2FFD06394",
        "C317C6C0411947887DFCE0A9B2270B5F", "8ACD4164453A4C1C0DACBC8C2ED0896C",
        "2BA5D280D05FBAF78A8B55BF5FD8D343", "DDF70B8350ED845F6D875B0C85961D39",
        "039FD445F0A6D65698D5146D498C8BDB", "22AE4D552D09558DEEEFC9518C01F4E2",
        "D5947EA67A7BD88DA577A28254EE44EF", "22698C92691EE76CAD72880F577EFEC3",
        "10ECA6E5E499742DDEC48434B767EBA1", "3D97E93A44C2CB1CE9AF5770A4BD1A34",
        "F89C438D5311FC8235C632629CE1F3A0", "4114C623ADF6DB0958FFA2DC27A2A828",
        "980089430C89563A5510DF5196E07040", "1D1FEFBD55AA23487CD2DEC4D370302D",
        "73A8AAE732EF445F3462353181168B23", "1D8116306AF7D70FE419226F35251687",
        "84EFA8A595B06C91A5A083440DAF5B50", "630EECD4A8A957A610765E01A1D07C45",
        "825A47AD6FCE09FEDB5D8F07DE6A2707", "0C472D25510DD0592B5130FB4272DECA",
        "3DA22A91B605A540E474383672C8D06C", "9A1C14309E4B246C9E7B485A7F41D046",
    }},
};

struct KnownAnswer {
    const char* label;
    std::string_view key;
    std::string_view plaintext;
    std::string_view ciphertext;
};

constexpr std::string_view zero128 = "00000000000000000000000000000000";
constexpr std::string_view zero192 = "000000000000000000000000000000000000000000000000";
constexpr std::string_view zero256 = "0000000000000000000000000000000000000000000000000000000000000000";
constexpr std::string_view highBit = "80000000000000000000000000000000";
constexpr std::string_view lowBit = "00000000000000000000000000000001";

// IBM ecb_vk.txt и ecb_vt.txt, первая и последняя запись каждой группы.
constexpr KnownAnswer knownAnswers[] = {
    {"ecb_vk.txt, 128 бит, I=1", highBit, zero128, "B3E2AD5608AC1B6733A7CB4FDF8F9952"},
    {"ecb_vk.txt, 128 бит, I=128", lowBit, zero128, "F65B8E5EAF04B33AD5FCF1B14874E059"},
    {"ecb_vk.txt, 192 бита, I=1", "800000000000000000000000000000000000000000000000",
     zero128, "FD04E0B77403BBDC72A370240B45B92D"},
    {"ecb_vk.txt, 192 бита, I=192", "000000000000000000000000000000000000000000000001",
     zero128, "2DD740E5E0E0CBE72EBDF2808410D55F"},
    {"ecb_vk.txt, 256 бит, I=1", "8000000000000000000000000000000000000000000000000000000000000000",
     zero128, "EA4FCDBA1EB0C533938AA9FA32B740F3"},
    {"ecb_vk.txt, 256 бит, I=256", "0000000000000000000000000000000000000000000000000000000000000001",
     zero128, "B5C218F26198EE763B863EDA24446609"},
    {"ecb_vt.txt, 128 бит, I=1", zero128, highBit, "D962EFEBA75817BF6ED24BBBB5B7820D"},
    {"ecb_vt.txt, 128 бит, I=128", zero128, lowBit, "45F21B1FD1099CB36C64435337BAB3E3"},
    {"ecb_vt.txt, 192 бита, I=1", zero192, highBit, "4433FCCBF2D4AA14783835D0968BB7A6"},
    {"ecb_vt.txt, 192 бита, I=128", zero192, lowBit, "70051777D259550440C9BB7884DFFBFA"},
    {"ecb_vt.txt, 256 бит, I=1", zero256, highBit, "7DEC45D013733A2FC3ACB05AC5EDCDA0"},
    {"ecb_vt.txt, 256 бит, I=128", zero256, lowBit, "5A991DB3C1149C0C16A523B8FC413C8D"},
};

struct TestReport {
    std::ostream& out;
    unsigned passed = 0;
    unsigned failed = 0;

    void expect(bool condition, std::string_view description) {
        if (condition) {
            ++passed;
        } else {
            ++failed;
            out << "Ошибка — " << description << '\n';
        }
    }

    void equalBlocks(const Mars::Block& actual, const Mars::Block& expected,
                     std::string_view description) {
        expect(actual == expected, description);
        if (actual != expected) {
            out << "  Ожидалось " << formatHexBlock(expected) << '\n'
                << "  Получено   " << formatHexBlock(actual) << '\n';
        }
    }
};

void checkKnownAnswer(TestReport& report, const Mars& cipher, const Mars::Block& plaintext,
                      const Mars::Block& ciphertext, const std::string& label) {
    report.equalBlocks(cipher.encryptBlock(plaintext), ciphertext, label + ", шифрование");
    report.equalBlocks(cipher.decryptBlock(ciphertext), plaintext, label + ", расшифрование");
}

void testKnownAnswers(TestReport& report) {
    for (const auto& group : tableVectors) {
        const Mars cipher(std::vector<std::uint8_t>(group.keyBits / 8, 0));
        auto plaintext = parseHexBlock(group.firstPlaintext);
        for (std::size_t i = 0; i < group.ciphertexts.size(); ++i) {
            const auto ciphertext = parseHexBlock(group.ciphertexts[i]);
            const std::string label = "ecb_tbl.txt, " + std::to_string(group.keyBits) +
                                      " бит, I=" + std::to_string(i + 1);
            checkKnownAnswer(report, cipher, plaintext, ciphertext, label);
            plaintext = ciphertext;  // Следующей проверке передаём значение из файла IBM.
        }
    }

    for (const auto& vector : knownAnswers) {
        const Mars cipher(parseHexKey(vector.key));
        checkKnownAnswer(report, cipher, parseHexBlock(vector.plaintext),
                         parseHexBlock(vector.ciphertext), vector.label);
    }
}

void testMonteCarlo(TestReport& report) {
    // IBM ecb_e_m.txt и ecb_d_m.txt, KEYSIZE=128, I=0.
    // Каждое ожидаемое значение относится к 10 000 применениям с одним ключом.
    const Mars cipher(parseHexKey(zero128));
    Mars::Block encrypted{};
    Mars::Block decrypted{};
    for (int i = 0; i < 10000; ++i) {
        encrypted = cipher.encryptBlock(encrypted);
        decrypted = cipher.decryptBlock(decrypted);
    }
    report.equalBlocks(encrypted, parseHexBlock("F28C7E672247DE249C04BE791BCE4065"),
                       "ecb_e_m.txt, 128 бит, I=0");
    report.equalBlocks(decrypted, parseHexBlock("7DE0F972F0053446F23350E0CF78F6F2"),
                       "ecb_d_m.txt, 128 бит, I=0");
}

void testKeySizes(TestReport& report) {
    const Mars::Block blocks[] = {
        {},
        parseHexBlock("FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF"),
        parseHexBlock("000102030405060708090A0B0C0D0E0F"),
    };

    for (std::size_t size = 16; size <= 56; size += 4) {
        std::vector<std::uint8_t> key(size);
        for (std::size_t i = 0; i < size; ++i) {
            key[i] = static_cast<std::uint8_t>(13 + 19 * i);
        }

        const Mars cipher(key);
        const std::string label = std::to_string(size * 8) + " бит";
        for (std::size_t i = 0; i < std::size(blocks); ++i) {
            const auto encrypted = cipher.encryptBlock(blocks[i]);
            report.equalBlocks(cipher.decryptBlock(encrypted), blocks[i],
                               "Восстановление блока " + std::to_string(i + 1) + ", " + label);
        }
        // Изменение последнего байта проверяет, что длинный ключ обрабатывается целиком.
        key.back() ^= 0x80u;
        const Mars changedKeyCipher(key);
        report.expect(cipher.encryptBlock(blocks[2]) != changedKeyCipher.encryptBlock(blocks[2]),
                      "Изменение последнего байта ключа, " + label);
        report.expect(parseHexKey(std::string(size * 2, '0')).size() == size,
                      "Разбор HEX-ключа, " + label);
    }
}

template<typename Operation>
bool rejectsInput(Operation operation) {
    try {
        operation();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

void testInputValidation(TestReport& report) {
    for (std::size_t size : {0, 15, 17, 18, 19, 55, 57, 60}) {
        report.expect(rejectsInput([size] { Mars cipher(std::vector<std::uint8_t>(size, 0)); }),
                      "Отклонение ключа длиной " + std::to_string(size) + " байт");
    }

    const std::string invalidKeys[] = {
        "", std::string(30, '0'), std::string(33, '0'), std::string(36, '0'),
        std::string(120, '0'), "g0000000000000000000000000000000",
        "0000000000000000000000000000000 ",
    };
    for (const auto& key : invalidKeys) {
        report.expect(rejectsInput([&key] { parseHexKey(key); }),
                      "Отклонение неверного HEX-ключа '" + key + "'");
    }

    const std::string invalidBlocks[] = {
        "", std::string(30, '0'), std::string(31, '0'), std::string(34, '0'),
        "0000000000000000000000000000000Z", "000000000000000 0000000000000000",
    };
    for (const auto& block : invalidBlocks) {
        report.expect(rejectsInput([&block] { parseHexBlock(block); }),
                      "Отклонение неверного HEX-блока '" + block + "'");
    }

    for (std::size_t size : {0, 15, 17}) {
        report.expect(rejectsInput([size] { parseTextBlock(std::string(size, 'a')); }),
                      "Отклонение текста длиной " + std::to_string(size) + " байт");
    }
    report.expect(formatHexBlock(parseHexBlock("000102030405060708090a0b0c0d0e0f")) ==
                  "000102030405060708090A0B0C0D0E0F", "Разбор и форматирование HEX");
    report.equalBlocks(parseTextBlock(u8"Привет!!!!"), parseHexBlock("D09FD180D0B8D0B2D0B5D18221212121"),
                       "Разбор 16 байт текста UTF-8");
}

}  // namespace

bool runMarsTests(std::ostream& out) {
    TestReport report{out};
    testKnownAnswers(report);
    testMonteCarlo(report);
    testKeySizes(report);
    testInputValidation(report);
    out << "Проверок пройдено " << report.passed << " из " << report.passed + report.failed
        << '\n';
    return report.failed == 0;
}
