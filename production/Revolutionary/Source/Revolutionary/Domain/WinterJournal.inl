// Included inside Story after RidgePromise.
static constexpr const char *WinterTag = "ALDER9 WINTER-1\n";
static disk::Status splitWinter(const std::string &body, std::string &ledger, std::string &inner) {
    return splitReceipt(body, ledger, inner, WinterTag, "WINTER-SHARE ", "ALDER8 ");
}
std::string saveWinter() const {
    if (!winter::valid(winterShare, *this))
        return {};
    const auto native = savePromise();
    if (native.empty() || !winterShare.active())
        return native;
    const auto ledger = winter::encode(winterShare);
    if (!promise.active() || ledger.empty() || ledger.size() > 2048)
        return {};
    return disk::pack(1, WinterTag + std::to_string(ledger.size()) + "\n" + ledger + native);
}
bool loadWinter(const std::string &data) {
    const auto record = disk::unpack(data);
    if (record.status != disk::Status::Valid || record.generation != 1)
        return false;
    if (record.body.compare(0, 7, "ALDER9 "))
        return loadPromise(data);
    Story next;
    std::string ledger, inner;
    if (splitWinter(record.body, ledger, inner) != disk::Status::Valid ||
        !next.loadPromise(disk::pack(1, inner)) || !winter::decode(ledger, next.winterShare, next) ||
        !next.winterShare.active() || next.saveWinter() != data)
        return false;
    next.message = "The winter share and Orchard promise are restored.";
    *this = std::move(next);
    return true;
}
