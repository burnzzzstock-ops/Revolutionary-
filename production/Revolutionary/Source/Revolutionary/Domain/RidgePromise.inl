// Included inside Story after OrchardEconomyJournal.
static constexpr const char *PromiseTag = "ALDER8 PROMISE-1\n";
static disk::Status splitReceipt(const std::string &body, std::string &ledger, std::string &inner,
                                 const char *tag, const std::string &prefix, const char *expected) {
    using disk::Status;
    const size_t start = std::char_traits<char>::length(tag);
    if (body.compare(0, start, tag))
        return Status::Unsupported;
    const auto end = body.find('\n', start);
    if (end == std::string::npos || end - start > 5)
        return Status::Invalid;
    size_t count = 0;
    std::istringstream in(body.substr(start, end - start));
    if (!(in >> count) || !count || count > 2048 || count >= body.size() - end - 1 ||
        body.substr(start, end - start) != std::to_string(count))
        return Status::Invalid;
    ledger = body.substr(end + 1, count);
    if (ledger.compare(0, prefix.size(), prefix))
        return Status::Invalid;
    if (ledger.compare(prefix.size(), 2, "1 "))
        return Status::Unsupported;
    const auto nested = disk::unpack(body.substr(end + 1 + count));
    if (nested.status != Status::Valid)
        return nested.status;
    if (nested.generation != 1)
        return Status::Invalid;
    if (nested.body.compare(0, 7, expected))
        return !nested.body.compare(0, start, tag) ? Status::Invalid : Status::Unsupported;
    inner = nested.body;
    return Status::Valid;
}
static disk::Status splitPromise(const std::string &body, std::string &ledger, std::string &inner) {
    return splitReceipt(body, ledger, inner, PromiseTag, "RIDGE-PROMISE ", "ALDER7 ");
}
std::string savePromise() const {
    if (!ridgepromise::valid(promise, *this))
        return {};
    const auto native = saveRidge();
    if (native.empty() || !promise.active())
        return native;
    const auto ledger = ridgepromise::encode(promise);
    return disk::pack(1, PromiseTag + std::to_string(ledger.size()) + "\n" + ledger + native);
}
bool loadPromise(const std::string &data) {
    const auto record = disk::unpack(data);
    if (record.status != disk::Status::Valid || record.generation != 1)
        return false;
    if (record.body.compare(0, 7, "ALDER8 ")) {
        Story next;
        if (!next.loadRidge(data))
            return false;
        *this = std::move(next);
        return true;
    }
    Story next;
    std::string ledger, inner;
    if (splitPromise(record.body, ledger, inner) != disk::Status::Valid ||
        !next.loadRidge(disk::pack(1, inner)) || !ridgepromise::decode(ledger, next.promise, next) ||
        !next.promise.active() || next.savePromise() != data)
        return false;
    next.message = "The Orchard promise and its receipt are restored.";
    *this = std::move(next);
    return true;
}
